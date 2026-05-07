#include "storage/storage.hpp"

#include <userver/components/component_context.hpp>
#include <userver/mongo/cluster.hpp>
#include <userver/mongo/query.hpp>
#include <userver/mongo/update.hpp>
#include <userver/redis/commands.hpp>
#include <userver/utils/assert.hpp>

namespace storage {

Storage::Storage(const userver::components::ComponentConfig& config, 
                 const userver::components::ComponentContext& component_context)
    : LoggableComponentBase(config, component_context) {
    // Инициализация клиентов из контекста компонентов userver
    mongo_client_ = component_context.FindComponent<userver::mongo::Cluster>("mongo").GetClient();
    redis_client_ = component_context.FindComponent<userver::redis::Client>("redis-client").GetClient();
}

bool Storage::RegisterUser(const std::string& login, const std::string& first_name,
                           const std::string& last_name, const std::string& password) {
    auto collection = mongo_client_->GetCollection(kUsersCollection);
    
    // AsOptionalSingleRow для корректного парсинга
    auto existing = collection.Find(mongo::query::Make("login", login)).AsOptionalSingleRow<models::User>();
    if (existing) {
        return false;
    }
    
    models::User user{};
    user.login = login;
    user.first_name = first_name;
    user.last_name = last_name;
    user.password_hash = password;
    
    collection.Insert(user);
    return true;
}

std::optional<models::User> Storage::GetUserByLogin(const std::string& login) {
    auto collection = mongo_client_->GetCollection(kUsersCollection);
    return collection.Find(mongo::query::Make("login", login)).AsOptionalSingleRow<models::User>();
}

std::vector<models::User> Storage::FindUsersByMask(const std::string& mask) {
    auto collection = mongo_client_->GetCollection(kUsersCollection);
    // regex для поиска по маске
    auto query = mongo::query::Make("first_name", mongo::query::Make("$regex", mask));
    return collection.Find(query).AsVector<models::User>();
}

bool Storage::CreateExercise(const std::string& name, const std::string& category, int difficulty) {
    auto collection = mongo_client_->GetCollection(kExercisesCollection);
    
    models::Exercise exercise{};
    exercise.name = name;
    exercise.category = category;
    exercise.difficulty = difficulty;
    
    collection.Insert(exercise);
    return true;
}

std::vector<models::Exercise> Storage::GetExercises(const std::string& category, int difficulty) {
    auto collection = mongo_client_->GetCollection(kExercisesCollection);
    
    mongo::query::Query query;
    if (!category.empty()) {
        query = mongo::query::Make("category", category);
    }
    if (difficulty > 0) {
        query.Append("difficulty", difficulty);
    }
    
    return collection.Find(query).AsVector<models::Exercise>();
}

bool Storage::CreateWorkout(const std::string& user_id, const std::string& date) {
    auto collection = mongo_client_->GetCollection(kWorkoutsCollection);
    
    models::Workout workout{};
    workout.user_id = user_id;
    workout.date = date;
    
    collection.Insert(workout);
    return true;
}

bool Storage::AddExerciseToWorkout(const std::string& workout_id, const std::string& exercise_id) {
    auto collection = mongo_client_->GetCollection(kWorkoutsCollection);
    
    auto update = mongo::update::Make("$push", mongo::update::Make("exercise_ids", exercise_id));
    auto result = collection.UpdateOne(mongo::query::Make("_id", workout_id), update);
    
    return result.MatchedCount() > 0;
}

std::vector<models::Workout> Storage::GetUserWorkouts(const std::string& user_id) {
    auto collection = mongo_client_->GetCollection(kWorkoutsCollection);
    return collection.Find(mongo::query::Make("user_id", user_id)).AsVector<models::Workout>();
}

std::optional<std::string> Storage::GetCache(const std::string& key) {
    auto reply = redis_client_->Get(key);
    if (reply) {
        return reply->AsString();
    }
    return std::nullopt;
}

void Storage::SetCache(const std::string& key, const std::string& value, int ttl_seconds) {
    redis_client_->Set(key, value, std::chrono::seconds(ttl_seconds));
}

void Storage::DeleteCache(const std::string& key) {
    redis_client_->Del(key);
}

bool Storage::CheckRateLimit(const std::string& key, int limit, int window_seconds) {
    
    auto& client = redis_client_;
    
    auto now = std::chrono::system_clock::now();
    auto timestamp = std::chrono::duration_cast<std::chrono::seconds>(now.time_since_epoch()).count();
    
    auto pipeline = client->CreatePipeline();
    // Удаляем старые записи за пределами окна
    pipeline.ZRemRangeByScore(key, "0", std::to_string(timestamp - window_seconds));
    // Добавляем текущий запрос
    pipeline.ZAdd(key, std::to_string(timestamp), std::to_string(timestamp));
    // Считаем количество элементов в окне
    pipeline.ZCard(key);
    // Устанавливаем TTL на ключ
    pipeline.Expire(key, window_seconds);
    
    auto replies = pipeline.Exec();
    
    // результат ZCard
    auto count = replies[2].AsInt64();
    return count <= limit;
}

}
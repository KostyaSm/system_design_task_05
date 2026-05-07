#pragma once

#include <string>
#include <vector>
#include <optional>

#include <userver/components/component_context.hpp>
#include <userver/components/loggable_component_base.hpp>
#include <userver/mongo/client.hpp>
#include <userver/redis/client.hpp>

namespace models {

struct User {
    std::string id;
    std::string login;
    std::string first_name;
    std::string last_name;
    std::string password_hash;
    bool is_premium = false;
};

struct Exercise {
    std::string id;
    std::string name;
    std::string category;
    int difficulty;
};

struct Workout {
    std::string id;
    std::string user_id;
    std::string date;
    std::vector<std::string> exercise_ids;
};

}

namespace storage {

class Storage final : public userver::components::LoggableComponentBase {
public:
    static constexpr auto kName = "storage";
    
    Storage(const userver::components::ComponentConfig& config, const userver::components::ComponentContext& component_context);

    bool RegisterUser(const std::string& login, const std::string& first_name, 
                      const std::string& last_name, const std::string& password);
    std::optional<models::User> GetUserByLogin(const std::string& login);
    std::vector<models::User> FindUsersByMask(const std::string& mask);

    bool CreateExercise(const std::string& name, const std::string& category, int difficulty);
    std::vector<models::Exercise> GetExercises(const std::string& category = "", int difficulty = 0);

    bool CreateWorkout(const std::string& user_id, const std::string& date);
    bool AddExerciseToWorkout(const std::string& workout_id, const std::string& exercise_id);
    std::vector<models::Workout> GetUserWorkouts(const std::string& user_id);
    
    std::optional<std::string> GetCache(const std::string& key);
    void SetCache(const std::string& key, const std::string& value, int ttl_seconds);
    void DeleteCache(const std::string& key);

    bool CheckRateLimit(const std::string& key, int limit, int window_seconds);

private:
    mongo::ClientPtr mongo_client_;
    redis::ClientPtr redis_client_;
    
    const std::string kUsersCollection = "users";
    const std::string kExercisesCollection = "exercises";
    const std::string kWorkoutsCollection = "workouts";
};

}
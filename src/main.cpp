#include <userver/clients/dns/component.hpp>
#include <userver/clients/http/component.hpp>
#include <userver/components/component_list.hpp>
#include <userver/server/handlers/ping.hpp>
#include <userver/server/handlers/server_monitor.hpp>
#include <userver/utils/daemon_run.hpp>

#include "storage/storage.hpp"
#include "handlers/user_handlers.hpp"
#include "handlers/exercise_handlers.hpp"
#include "handlers/workout_handlers.hpp"
#include "handlers/auth_handlers.hpp"

int main(int argc, char* argv[]) {
    auto component_list = userver::components::ComponentList{};

    component_list.Append<userver::clients::dns::Component>();
    component_list.Append<userver::clients::http::Component>();
    component_list.Append<userver::server::handlers::Ping>();
    component_list.Append<userver::server::handlers::ServerMonitor>();

    // Redis Client
    component_list.Append<userver::redis::Client>("redis-client");

    // MongoDB Cluster
    component_list.Append<userver::mongo::Cluster>("mongo");

    // Custom Storage Component
    component_list.Append<storage::Storage>();

    // Handlers
    component_list.Append<handlers::GetUserByLogin>();
    component_list.Append<handlers::FindUsersByMask>();
    component_list.Append<handlers::RegisterUser>();
    
    // Auth
    component_list.Append<handlers::LoginUser>();

    component_list.Append<handlers::GetExercises>();
    component_list.Append<handlers::CreateExercise>();
    
    component_list.Append<handlers::CreateWorkout>();
    component_list.Append<handlers::GetUserWorkouts>();
    component_list.Append<handlers::GetWorkoutStats>();

    return userver::utils::DaemonMain(argc, argv, component_list);
}
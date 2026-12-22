cmake_minimum_required(VERSION 3.15)
project(TimeKitchenTests LANGUAGES CXX)
enable_testing()
set(core "${CMAKE_CURRENT_SOURCE_DIR}/../Classes")
add_executable(order_tests OrderTests.cpp
    ${core}/Ingredient.cpp ${core}/Plate.cpp ${core}/Recipe.cpp
    ${core}/Order.cpp ${core}/RewardPolicy.cpp ${core}/OrderManager.cpp ${core}/DeliveryStation.cpp ${core}/DishFeedback.cpp)
target_include_directories(order_tests PRIVATE "${core}")
target_compile_features(order_tests PRIVATE cxx_std_14)
if(MSVC)
    target_compile_options(order_tests PRIVATE /utf-8)
endif()
foreach(scenario invalid priority timeout recipe combo reset interruption
                 missing quantity state ambiguity preview priority_preview unrelated
                 rush vip special_fifo special_combo special_failure)
    add_test(NAME order_${scenario} COMMAND order_tests ${scenario})
endforeach()

add_executable(map_tests MapTests.cpp
    ${core}/KitchenMap.cpp ${core}/MapValidator.cpp ${core}/GameManager.cpp
    ${core}/LevelConfig.cpp ${core}/LevelMechanic.cpp
    ${core}/PlateManager.cpp ${core}/Player.cpp ${core}/PlayerInteraction.cpp ${core}/IngredientSource.cpp
    ${core}/IngredientRuleManager.cpp ${core}/Ingredient.cpp ${core}/Plate.cpp
    ${core}/WorkStation.cpp ${core}/ChoppingStation.cpp ${core}/CookingStation.cpp
    ${core}/PlatingStation.cpp ${core}/Recipe.cpp ${core}/Order.cpp ${core}/RewardPolicy.cpp
    ${core}/OrderManager.cpp ${core}/DeliveryStation.cpp ${core}/DishFeedback.cpp)
target_include_directories(map_tests PRIVATE "${core}")
target_compile_features(map_tests PRIVATE cxx_std_14)
if(MSVC)
    target_compile_options(map_tests PRIVATE /utf-8)
endif()
foreach(scenario levels delivery coop editor storage save_retry invalid shift shift_cycles
                 lesson lesson_skip lesson_pause rating summary three_stars burn_count coop_summary
                 counter_slots counter_handoff counter_cooking counter_plate counter_reach
                 wash_cycle wash_discard wash_coop wash_wrong wash_config wash_legacy wash_timeout dish_hint prep_hint
                 special_levels special_delivery special_time
                 zone_exchange twin_cooking moving_mash moving_exchange expanded_editor expanded_coop)
    add_test(NAME map_${scenario} COMMAND map_tests ${scenario})
endforeach()
foreach(players 1 2)
    foreach(level RANGE 1 4)
        add_test(NAME flow_${players}p_level_${level} COMMAND map_tests flow ${players} ${level})
    endforeach()
endforeach()

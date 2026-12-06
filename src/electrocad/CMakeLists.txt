# Standalone model target is used by ElectroCAD's focused unit tests.
# The same implementation is also compiled into QElectroTech's shared object
# library below, because upstream test executables link that object library.
find_package(Qt6 REQUIRED COMPONENTS Core Test)

add_library(electrocad_core OBJECT
    electricalmodel.cpp
    electricalmodel.h
    topologycommandscope.cpp
    topologycommandscope.h
)

target_compile_features(electrocad_core PUBLIC cxx_std_17)
target_include_directories(electrocad_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(electrocad_core PUBLIC Qt6::Core)

# QElectroTech's application and its native test executables all consume
# qelectrotech_objects. Compile both ElectroCAD implementation units there so
# every consumer of the adapter also receives its model definitions.
target_sources(qelectrotech_objects PRIVATE
    electricalmodel.cpp
    electricalmodel.h
    topologycommandscope.cpp
    topologycommandscope.h
    qetdiagramadapter.cpp
    qetdiagramadapter.h
    qetdiagramtopology.cpp
    qetdiagramtopology.h
    editorcommandbridge.cpp
    editorcommandbridge.h
)
target_include_directories(qelectrotech_objects PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
)

include(CTest)
if(BUILD_TESTING)
    add_executable(electrocad_model_tests
        tests/electricalmodel_tests.cpp
    )
    target_link_libraries(electrocad_model_tests PRIVATE electrocad_core)
    add_test(NAME electrocad_model_tests COMMAND electrocad_model_tests)

    add_executable(electrocad_model_diff_tests
        tests/model_diff_tests.cpp
    )
    target_link_libraries(electrocad_model_diff_tests PRIVATE electrocad_core)
    add_test(NAME electrocad_model_diff_tests COMMAND electrocad_model_diff_tests)

    add_executable(electrocad_persistence_tests
        tests/persistence_tests.cpp
    )
    target_link_libraries(electrocad_persistence_tests PRIVATE electrocad_core)
    add_test(NAME electrocad_persistence_tests COMMAND electrocad_persistence_tests)

    add_executable(electrocad_persistence_integration_tests
        tests/persistence_integration_tests.cpp
    )
    target_link_libraries(electrocad_persistence_integration_tests PRIVATE electrocad_core)
    target_include_directories(electrocad_persistence_integration_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    add_test(NAME electrocad_persistence_integration_tests COMMAND electrocad_persistence_integration_tests)

    add_executable(electrocad_editor_command_tests
        tests/editorcommandbridge_tests.cpp
    )
    set_target_properties(electrocad_editor_command_tests PROPERTIES AUTOMOC ON)
    target_link_libraries(electrocad_editor_command_tests PRIVATE electrocad_core Qt6::Test)
    target_include_directories(electrocad_editor_command_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    add_test(NAME electrocad_editor_command_tests COMMAND electrocad_editor_command_tests)
endif()

# Standalone model target is used by ElectroCAD's focused unit tests.
# The same implementation is also compiled into QElectroTech's shared object
# library below, because upstream test executables link that object library.
find_package(Qt6 REQUIRED COMPONENTS Core Gui Test)
find_package(OpenSSL REQUIRED COMPONENTS Crypto)

add_library(electrocad_core OBJECT
    electricalmodel.cpp
    electricalmodel.h
    topologycommandscope.cpp
    topologycommandscope.h
    circuitdesign.cpp
    circuitdesign.h
    circuitcatalog.cpp
    circuitcatalog.h
    circuitassignment.cpp
    circuitassignment.h
    circuitassignmentstore.cpp
    circuitassignmentstore.h
    circuitassignmentblock.cpp
    circuitassignmentblock.h
    circuitassignmenteditor.cpp
    circuitassignmenteditor.h
    circuitassignmentcommandbridge.cpp
    circuitassignmentcommandbridge.h
    identificationservice.cpp
    identificationservice.h
    labelcatalog.cpp
    labelcatalog.h
    labelexport.cpp
    labelexport.h
    designreport.cpp
    designreport.h
    bom.cpp
    bom.h
    quotationmodel.cpp
    quotationmodel.h
    quotationbomimporter.cpp
    quotationbomimporter.h
    quotationrevision.cpp
    quotationrevision.h
    quotationrevisionstore.cpp
    quotationrevisionstore.h
    documentprofile.cpp
    documentprofile.h
    documentprofilestore.cpp
    documentprofilestore.h
    documentsnapshot.cpp
    documentsnapshot.h
    documentsnapshotstore.cpp
    documentsnapshotstore.h
    documentpdfexporter.cpp
    documentpdfexporter.h
)

target_compile_features(electrocad_core PUBLIC cxx_std_17)
target_include_directories(electrocad_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(electrocad_core PUBLIC Qt6::Core Qt6::Gui)

# Keep the licensing dependency isolated from the CAD application until the
# verifier is deliberately integrated into the client startup/activation flow.
add_library(electrocad_licensing STATIC
    license.cpp
    license.h
)
target_compile_features(electrocad_licensing PUBLIC cxx_std_17)
target_include_directories(electrocad_licensing PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(electrocad_licensing PUBLIC Qt6::Core OpenSSL::Crypto)

add_executable(electrocad-license-tool license_tool.cpp)
target_compile_features(electrocad-license-tool PRIVATE cxx_std_17)
target_link_libraries(electrocad-license-tool PRIVATE electrocad_licensing)

# QElectroTech's application and its native test executables all consume
# qelectrotech_objects. Compile both ElectroCAD implementation units there so
# every consumer of the adapter also receives its model definitions.
target_sources(qelectrotech_objects PRIVATE
    electricalmodel.cpp
    electricalmodel.h
    topologycommandscope.cpp
    topologycommandscope.h
    circuitdesign.cpp
    circuitdesign.h
    circuitcatalog.cpp
    circuitcatalog.h
    circuitassignment.cpp
    circuitassignment.h
    circuitassignmentstore.cpp
    circuitassignmentstore.h
    circuitassignmentblock.cpp
    circuitassignmentblock.h
    circuitassignmentpersistence.cpp
    circuitassignmentpersistence.h
    circuitassignmenteditor.cpp
    circuitassignmenteditor.h
    circuitassignmentcommandbridge.cpp
    circuitassignmentcommandbridge.h
    circuitassignmentdocumentstore.cpp
    circuitassignmentdocumentstore.h
    circuitassignmentdocumentsession.cpp
    circuitassignmentdocumentsession.h
    circuitassignmentdialog.cpp
    circuitassignmentdialog.h
    identificationservice.cpp
    identificationservice.h
    identificationpersistence.cpp
    identificationpersistence.h
    labelcatalog.cpp
    labelcatalog.h
    labelexport.cpp
    labelexport.h
    designreport.cpp
    designreport.h
    bom.cpp
    bom.h
    quotationmodel.cpp
    quotationmodel.h
    quotationbomimporter.cpp
    quotationbomimporter.h
    quotationrevision.cpp
    quotationrevision.h
    quotationrevisionstore.cpp
    quotationrevisionstore.h
    documentprofile.cpp
    documentprofile.h
    documentprofilestore.cpp
    documentprofilestore.h
    documentsnapshot.cpp
    documentsnapshot.h
    documentsnapshotstore.cpp
    documentsnapshotstore.h
    documentpdfexporter.cpp
    documentpdfexporter.h
    documentprofiledialog.cpp
    documentprofiledialog.h
    qetdiagramadapter.cpp
    qetdiagramadapter.h
    potentialprojection.cpp
    potentialprojection.h
    qetdiagramtopology.cpp
    qetdiagramtopology.h
    editorcommandbridge.cpp
    editorcommandbridge.h
)
target_include_directories(qelectrotech_objects PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR})

include(CTest)
if(BUILD_TESTING)
    add_executable(electrocad_license_tests
        tests/license_tests.cpp
    )
    set_target_properties(electrocad_license_tests PROPERTIES AUTOMOC ON)
    target_link_libraries(electrocad_license_tests PRIVATE electrocad_licensing Qt6::Test)
    add_test(NAME electrocad_license_tests COMMAND electrocad_license_tests)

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

    add_executable(electrocad_circuit_design_tests
        tests/circuit_design_tests.cpp
    )
    target_link_libraries(electrocad_circuit_design_tests PRIVATE electrocad_core)
    add_test(NAME electrocad_circuit_design_tests COMMAND electrocad_circuit_design_tests)

    add_executable(electrocad_circuit_catalog_tests
        tests/circuit_catalog_tests.cpp
    )
    target_link_libraries(electrocad_circuit_catalog_tests PRIVATE electrocad_core)
    add_test(NAME electrocad_circuit_catalog_tests COMMAND electrocad_circuit_catalog_tests)

    add_executable(electrocad_circuit_assignment_tests
        tests/circuit_assignment_tests.cpp
    )
    target_link_libraries(electrocad_circuit_assignment_tests PRIVATE electrocad_core)
    add_test(NAME electrocad_circuit_assignment_tests COMMAND electrocad_circuit_assignment_tests)

    add_executable(electrocad_circuit_persistence_tests
        tests/circuit_persistence_tests.cpp
    )
    target_link_libraries(electrocad_circuit_persistence_tests PRIVATE electrocad_core)
    add_test(NAME electrocad_circuit_persistence_tests COMMAND electrocad_circuit_persistence_tests)

    add_executable(electrocad_circuit_assignment_block_tests
        tests/circuit_assignment_block_tests.cpp
    )
    target_link_libraries(electrocad_circuit_assignment_block_tests PRIVATE electrocad_core)
    add_test(NAME electrocad_circuit_assignment_block_tests COMMAND electrocad_circuit_assignment_block_tests)

    add_executable(electrocad_circuit_editor_tests
        tests/circuit_editor_tests.cpp
    )
    target_link_libraries(electrocad_circuit_editor_tests PRIVATE electrocad_core)
    add_test(NAME electrocad_circuit_editor_tests COMMAND electrocad_circuit_editor_tests)

    add_executable(electrocad_circuit_assignment_undo_tests
        tests/circuit_assignment_undo_tests.cpp
    )
    target_link_libraries(electrocad_circuit_assignment_undo_tests PRIVATE electrocad_core)
    add_test(NAME electrocad_circuit_assignment_undo_tests COMMAND electrocad_circuit_assignment_undo_tests)

    add_executable(electrocad_label_export_tests
        tests/label_export_tests.cpp
    )
    target_link_libraries(electrocad_label_export_tests PRIVATE electrocad_core)
    add_test(NAME electrocad_label_export_tests COMMAND electrocad_label_export_tests)

    add_executable(electrocad_identification_tests
        tests/identification_tests.cpp
    )
    target_link_libraries(electrocad_identification_tests PRIVATE electrocad_core)
    add_test(NAME electrocad_identification_tests COMMAND electrocad_identification_tests)

    add_executable(electrocad_design_integration_tests
        tests/design_integration_tests.cpp
    )
    target_link_libraries(electrocad_design_integration_tests PRIVATE electrocad_core)
    add_test(NAME electrocad_design_integration_tests COMMAND electrocad_design_integration_tests)

    add_executable(electrocad_design_report_project_tests
        tests/design_report_project_tests.cpp
    )
    target_link_libraries(electrocad_design_report_project_tests PRIVATE electrocad_core)
    add_test(NAME electrocad_design_report_project_tests COMMAND electrocad_design_report_project_tests)

    add_executable(electrocad_bom_tests
        tests/bom_tests.cpp
    )
    target_link_libraries(electrocad_bom_tests PRIVATE electrocad_core)
    add_test(NAME electrocad_bom_tests COMMAND electrocad_bom_tests)

    add_executable(electrocad_label_export_project_tests
        tests/label_export_project_tests.cpp
    )
    target_link_libraries(electrocad_label_export_project_tests PRIVATE electrocad_core)
    add_test(NAME electrocad_label_export_project_tests COMMAND electrocad_label_export_project_tests)

    add_executable(electrocad_quotation_model_tests
        tests/quotation_model_tests.cpp
    )
    target_link_libraries(electrocad_quotation_model_tests PRIVATE electrocad_core)
    add_test(NAME electrocad_quotation_model_tests COMMAND electrocad_quotation_model_tests)

    add_executable(electrocad_quotation_bom_importer_tests
        tests/quotation_bom_importer_tests.cpp
    )
    target_link_libraries(electrocad_quotation_bom_importer_tests PRIVATE electrocad_core)
    add_test(NAME electrocad_quotation_bom_importer_tests COMMAND electrocad_quotation_bom_importer_tests)

    add_executable(electrocad_quotation_revision_store_tests
        tests/quotation_revision_store_tests.cpp
    )
    target_link_libraries(electrocad_quotation_revision_store_tests PRIVATE electrocad_core)
    add_test(NAME electrocad_quotation_revision_store_tests COMMAND electrocad_quotation_revision_store_tests)

    add_executable(electrocad_documentprofile_tests
        tests/documentprofile_tests.cpp
    )
    target_link_libraries(electrocad_documentprofile_tests PRIVATE electrocad_core)
    add_test(NAME electrocad_documentprofile_tests COMMAND electrocad_documentprofile_tests)

    add_executable(electrocad_documentprofilestore_tests
        tests/documentprofilestore_tests.cpp
    )
    target_link_libraries(electrocad_documentprofilestore_tests PRIVATE electrocad_core)
    add_test(NAME electrocad_documentprofilestore_tests COMMAND electrocad_documentprofilestore_tests)

    add_executable(electrocad_document_snapshot_tests
        tests/document_snapshot_tests.cpp
    )
    target_link_libraries(electrocad_document_snapshot_tests PRIVATE electrocad_core)
    add_test(NAME electrocad_document_snapshot_tests COMMAND electrocad_document_snapshot_tests)

    add_executable(electrocad_document_pdf_exporter_tests
        tests/document_pdf_exporter_tests.cpp
    )
    target_link_libraries(electrocad_document_pdf_exporter_tests PRIVATE electrocad_core)
    add_test(NAME electrocad_document_pdf_exporter_tests COMMAND electrocad_document_pdf_exporter_tests)
endif()

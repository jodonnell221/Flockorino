# Separate from chatterino-test, which does not build against the current
# sources.
add_executable(flockorino-adaptcards-test
    CardCatalog.cpp
    CollectorPage.cpp
    ${PROJECT_SOURCE_DIR}/src/providers/adaptcards/CollectorPage.cpp
    MessageParser.cpp
    ${PROJECT_SOURCE_DIR}/src/providers/adaptcards/MessageParser.cpp
    ${PROJECT_SOURCE_DIR}/src/providers/adaptcards/CardCatalog.cpp
)
target_include_directories(flockorino-adaptcards-test
    PRIVATE ${PROJECT_SOURCE_DIR}/src)
target_compile_definitions(flockorino-adaptcards-test
    PRIVATE CATALOG_PATH="${PROJECT_SOURCE_DIR}/resources/adaptcards/catalog.json")
target_link_libraries(flockorino-adaptcards-test
    PRIVATE Qt${MAJOR_QT_VERSION}::Core GTest::gtest_main)

include(GoogleTest)
gtest_discover_tests(flockorino-adaptcards-test)

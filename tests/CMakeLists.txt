set(TESTS
    valuetest
    storagetest
    serializertest
    repositorytest
    repltest
    servertest
)

foreach(test IN LISTS TESTS)
    add_executable(${test} ${test}.cpp)
    target_link_libraries(${test} PRIVATE minikvdb_lib)
    add_test(NAME ${test} COMMAND ${test})
endforeach()

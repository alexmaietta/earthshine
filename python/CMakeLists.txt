set(EARTHSHINE_PYTHON_ROOT "${PROJECT_BINARY_DIR}/python")
set(EARTHSHINE_PYTHON_PACKAGE "${EARTHSHINE_PYTHON_ROOT}/earthshine")
set(EARTHSHINE_PYTHON_FILES earthshine/__init__.py earthshine/_errors.py earthshine/py.typed)

nanobind_add_module(
    _core
    STABLE_ABI
    NB_STATIC
    src/dataset.cpp
    src/geometry.cpp
    src/integrate.cpp
    src/land_fraction.cpp
    src/model.cpp
    src/module.cpp
    src/phase.cpp
    src/spectrum.cpp)
target_link_libraries(_core PRIVATE earthshine::earthshine earthshine_warnings)
target_include_directories(_core SYSTEM PRIVATE ${Python_INCLUDE_DIRS})
foreach(nanobind IN ITEMS nanobind-static nanobind-static-abi3)
    if(TARGET ${nanobind})
        set_target_properties(${nanobind} PROPERTIES SYSTEM ON)
    endif()
endforeach()
set_target_properties(_core PROPERTIES LIBRARY_OUTPUT_DIRECTORY
                                       "$<1:${EARTHSHINE_PYTHON_PACKAGE}>")

foreach(file IN LISTS EARTHSHINE_PYTHON_FILES)
    configure_file("${file}" "${EARTHSHINE_PYTHON_ROOT}/${file}" COPYONLY)
endforeach()

nanobind_add_stub(
    earthshine_python_stubs
    MODULE earthshine._core
    OUTPUT "${EARTHSHINE_PYTHON_PACKAGE}/_core.pyi"
    PYTHON_PATH "${EARTHSHINE_PYTHON_ROOT}"
    DEPENDS _core)

install(
    TARGETS _core
    LIBRARY DESTINATION earthshine
            COMPONENT python)
install(
    FILES ${EARTHSHINE_PYTHON_FILES} "${EARTHSHINE_PYTHON_PACKAGE}/_core.pyi"
    DESTINATION earthshine
    COMPONENT python)

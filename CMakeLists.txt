if(NOT DEFINED libcore)
  message(FATAL_ERROR
    "advanced_network_paper must be built as part of an ns-3 CMake build. "
    "Module library variables not found.")
endif()

set(ANP_NS3_LIBS
  ${libcore}
  ${libnetwork}
  ${libinternet}
  ${libpoint-to-point}
  ${libapplications}
  ${libipv4-global-routing-helper}
)

# Keep contrib executables under build/ instead of /
string(REPLACE "${PROJECT_SOURCE_DIR}/" "" ANP_FOLDER "${CMAKE_CURRENT_SOURCE_DIR}")


set(ANP_LIB_SOURCES
  
)

set(ANP_LIB_HEADERS
  
)

set(ANP_HAVE_INTERNAL_LIB FALSE)
if(ANP_LIB_SOURCES)
  build_lib(
    LIBNAME advanced-network-paper
    SOURCE_FILES ${ANP_LIB_SOURCES}
    HEADER_FILES ${ANP_LIB_HEADERS}
    LIBRARIES_TO_LINK ${ANP_NS3_LIBS}
  )
  set(ANP_HAVE_INTERNAL_LIB TRUE)
endif()

set(ANP_SIM_LIBS ${ANP_NS3_LIBS})
if(ANP_HAVE_INTERNAL_LIB)
  list(PREPEND ANP_SIM_LIBS ${libadvanced-network-paper})
endif()

function(anp_add_sim EXECNAME SOURCE_FILE)
  build_exec(
    EXECNAME ${EXECNAME}
    SOURCE_FILES ${SOURCE_FILE}
    LIBRARIES_TO_LINK ${ANP_SIM_LIBS}
    EXECUTABLE_DIRECTORY_PATH ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/${ANP_FOLDER}/
  )
endfunction()

anp_add_sim(advanced-network-paper-01_simple_send_receive src/01_simple_send_receive.cc)

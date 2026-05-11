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
  ${libtraffic-control}
)

# Keep contrib executables under build/ instead of /
string(REPLACE "${PROJECT_SOURCE_DIR}/" "" ANP_FOLDER "${CMAKE_CURRENT_SOURCE_DIR}")


set(ANP_LIB_SOURCES
  src/log/log_writer.cc
  src/log/throughput_logger.cc
  src/log/link_utilization_logger.cc
  src/log/cwnd_logger.cc
  src/log/rtt_logger.cc
  src/log/retx_logger.cc
  src/log/drop_logger.cc
)

set(ANP_LIB_HEADERS
  src/log/log_writer.h
  src/log/periodic_logger.h
  src/log/throughput_logger.h
  src/log/link_utilization_logger.h
  src/log/cwnd_logger.h
  src/log/rtt_logger.h
  src/log/retx_logger.h
  src/log/drop_logger.h
)

set(ANP_HAVE_INTERNAL_LIB FALSE)
if(ANP_LIB_SOURCES)
  build_lib(
    LIBNAME advanced_network_paper
    SOURCE_FILES ${ANP_LIB_SOURCES}
    HEADER_FILES ${ANP_LIB_HEADERS}
    LIBRARIES_TO_LINK ${ANP_NS3_LIBS}
  )
  if(TARGET libadvanced_network_paper)
  target_include_directories(libadvanced_network_paper
    PUBLIC
      $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/src>
  )
  endif()
  set(ANP_HAVE_INTERNAL_LIB TRUE)
endif()

set(ANP_SIM_LIBS ${ANP_NS3_LIBS})
if(ANP_HAVE_INTERNAL_LIB)
  list(PREPEND ANP_SIM_LIBS ${libadvanced_network_paper})
endif()

function(anp_add_sim EXECNAME SOURCE_FILE)
  build_exec(
    EXECNAME ${EXECNAME}
    SOURCE_FILES ${SOURCE_FILE}
    LIBRARIES_TO_LINK ${ANP_SIM_LIBS}
    EXECUTABLE_DIRECTORY_PATH ${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/${ANP_FOLDER}/
  )
endfunction()

anp_add_sim(advanced-network-paper-01_simple_send_receive src/base/01_simple_send_receive.cc)
anp_add_sim(advanced-network-paper-02_log_test src/base/02_log_test.cc)
anp_add_sim(advanced-network-paper-03_cwnd_log_test src/base/03_cwnd_log_test.cc)
anp_add_sim(advanced-network-paper-04_multi_send_receive src/base/04_multi_send_receive.cc)
anp_add_sim(advanced-network-paper-05_simple_send_receive_bdp_queue src/base/05_simple_send_receive_bdp_queue.cc)
anp_add_sim(advanced-network-paper-06_multi_cca src/base/06_multi_cca.cc)

anp_add_sim(advanced-network-paper-symmetric_rtt_simulation src/symmetric_rtt_simulation.cc)
anp_add_sim(advanced-network-paper-symmetric_rtt_ecn_simulation src/symmetric_rtt_ecn_simulation.cc)

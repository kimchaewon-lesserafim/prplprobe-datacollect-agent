find_package(Threads REQUIRED)
find_package(Protobuf CONFIG)
if (NOT Protobuf_FOUND)
  find_package(Protobuf REQUIRED)
endif()
find_package(gRPC CONFIG REQUIRED)

if(CONFIG_SAH_PRPLPROBE_AGENT_USE_AMX)
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -DCONFIG_SAH_PRPLPROBE_AGENT_USE_AMX=${CONFIG_SAH_PRPLPROBE_AGENT_USE_AMX}")
    set(AMX_LDFLAGS
        amxb
        amxc
        amxp
        amxrt
        )
    set(AMX_SOURCES
        tr181_mqtt.cc
        )
endif()

set(SOURCES
    agent.cc
    backend.cc
    cloudevent.cc
    deviceinfo.cc
    grpc_server.cc
    mqtt.cc
    utils.cc
    ${AMX_SOURCES}
    )

source_group(TREE ${CMAKE_CURRENT_SOURCE_DIR} FILES ${SOURCES})

# For test target we need to link agent objects extect main function because it would be run.
# To avoid that undesired behaviour, we create an object lib (agent_obj) which is linked with both agent and test_agentexecutables.
# Agent will add agent.cc in addition to SOURCES files to add main function.
add_library(agent_obj OBJECT ${SOURCES})
target_include_directories(agent_obj PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/../include)
target_link_libraries(agent_obj PUBLIC Threads::Threads protobuf::libprotobuf gRPC::grpc++ gRPC::grpc++_reflection sahtrace mosquittopp prplprobe ${AMX_LDFLAGS})

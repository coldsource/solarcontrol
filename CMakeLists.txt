cmake_minimum_required(VERSION 3.10)

if(NOT CMAKE_BUILD_TYPE)
	set(CMAKE_BUILD_TYPE Release)
endif()

add_compile_definitions(VERSION="1.14")

message("Building for ${CMAKE_BUILD_TYPE} type")

project(solarcontrol)

aux_source_directory(src/mqtt srcMQTT)
aux_source_directory(src/http srcHTTP)
aux_source_directory(src/energy srcEnergy)
aux_source_directory(src/datetime srcDatetime)
aux_source_directory(src/control srcControl)
aux_source_directory(src/input srcInput)
aux_source_directory(src/device srcDevice)
aux_source_directory(src/device/electrical srcDeviceElectrical)
aux_source_directory(src/device/weather srcDeviceWeather)
aux_source_directory(src/thread srcThread)
aux_source_directory(src/utils srcUtils)
aux_source_directory(src/configuration srcConfiguration)
aux_source_directory(src/database srcDatabase)
aux_source_directory(src/websocket srcWebsocket)
aux_source_directory(src/api srcAPI)
aux_source_directory(src/display srcDisplay)
aux_source_directory(src/logs srcLogs)
aux_source_directory(src/weather srcWeather)
aux_source_directory(src/shelly srcShelly)
aux_source_directory(src/stat srcStat)
aux_source_directory(src/control srcControl)
aux_source_directory(src/sensor srcSensor)
aux_source_directory(src/sensor/weather srcSensorWeather)
aux_source_directory(src/sensor/input srcSensorInput)
aux_source_directory(src/sensor/sw srcSensorSW)
aux_source_directory(src/sensor/meter srcSensorMeter)
aux_source_directory(src/sensor/voltmeter srcSensorVoltmeter)
aux_source_directory(src/excpt srcExcpt)
aux_source_directory(src/upgrade srcUpgrade)

add_executable(solarcontrol
	${srcMQTT}
	${srcHTTP}
	${srcEnergy}
	${srcDatetime}
	${srcControl}
	${srcInput}
	${srcDevice}
	${srcDeviceElectrical}
	${srcDeviceWeather}
	${srcThread}
	${srcUtils}
	${srcConfiguration}
	${srcDatabase}
	${srcWebsocket}
	${srcAPI}
	${srcDisplay}
	${srcLogs}
	${srcWeather}
	${srcShelly}
	${srcStat}
	${srcControl}
	${srcSensor}
	${srcSensorWeather}
	${srcSensorInput}
	${srcSensorSW}
	${srcSensorMeter}
	${srcSensorVoltmeter}
	${srcExcpt}
	${srcUpgrade}
	
	src/solarcontrol.cpp
	)

include(CheckCXXCompilerFlag)
CHECK_CXX_COMPILER_FLAG("-std=c++20" COMPILER_SUPPORTS_CXX20)
if(COMPILER_SUPPORTS_CXX20)
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -std=c++20")
else()
    message(FATAL_ERROR "Compiler ${CMAKE_CXX_COMPILER} has no C++20 support.")
endif()

# Cached option, toggle with : cmake -DENABLE_TSAN=ON .. (or OFF)
# Best used with CMAKE_BUILD_TYPE=Debug. Cannot be combined with ASAN.
option(ENABLE_TSAN "Build with ThreadSanitizer" OFF)
if(ENABLE_TSAN)
	message("Building with ThreadSanitizer enabled")
	set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -fsanitize=thread -g -fno-omit-frame-pointer")
	set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -fsanitize=thread")
endif()

target_compile_options(solarcontrol PRIVATE -Wall -Wextra -Wpedantic -Wsuggest-override -Wsign-conversion -Wconversion -Wdelete-non-virtual-dtor -Wnon-virtual-dtor)

find_path(MYSQL_INCLUDE mysql.h /usr/include/mysql)
find_path(MARIADB_INCLUDE mysql.h /usr/include/mariadb)
if(MYSQL_INCLUDE)
	add_definitions(-DMYSQL_PATH_MYSQL)
	target_link_libraries(solarcontrol mysqlclient)
	message("Found mysql.h in /usr/include/mysql")
elseif(MARIADB_INCLUDE)
	add_definitions(-DMYSQL_PATH_MARIADB)
	target_link_libraries(solarcontrol mariadbclient)
	message("Found mysql.h in /usr/include/mariadb")
else()
	 message(FATAL_ERROR "Needing lib mysqlclient or mariadbclient")
endif()

target_link_libraries(solarcontrol mosquitto)
target_link_libraries(solarcontrol curl)
target_link_libraries(solarcontrol websockets)
target_link_libraries(solarcontrol atomic)

include_directories(include /usr/include)

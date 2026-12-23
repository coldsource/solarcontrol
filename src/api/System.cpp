/*
 * This file is part of SolarControl
 *
 * SolarControl is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * SolarControl is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with SolarControl. If not, see <http://www.gnu.org/licenses/>.
 *
 * Author: Thibault Kummer <bob@coldsource.net>
 */

#include <api/System.hpp>
#include <configuration/Json.hpp>
#include <excpt/API.hpp>

#include <fstream>
#include <iostream>
#include <sys/statvfs.h>

using namespace std;
using nlohmann::json;

namespace api
{

static string getOSReleaseValue(const string& key)
{
	std::ifstream file("/etc/os-release");
	std::string line;
	const std::string prefix = key + "=";

	while (std::getline(file, line))
	{
		if (line.compare(0, prefix.size(), prefix) != 0)
			continue;

		string value = line.substr(prefix.size());

		// Remove quotes
		if (value.size() >= 2 && ((value.front() == '"' && value.back() == '"') || (value.front() == '\'' && value.back() == '\'')))
			value = value.substr(1, value.size() - 2);

		return value;
	}

	return "N/A";
}

// Read a /proc/meminfo entry, returned in bytes. 0 if unknown.
static unsigned long long getMemInfoValue(const string &key)
{
	std::ifstream file("/proc/meminfo");
	std::string line;
	const std::string prefix = key + ":";

	while(std::getline(file, line))
	{
		if(line.compare(0, prefix.size(), prefix)!=0)
			continue;

		// Format : « MemAvailable:   123456 kB » - stoull skips leading spaces and stops at « kB »
		return stoull(line.substr(prefix.size())) * 1024;
	}

	return 0;
}

json System::HandleMessage(const string& cmd, const configuration::Json& /*j_params*/)
{
	json j_res;

	if(cmd=="version")
	{
		j_res["core"] = VERSION;
		j_res["os_id"] = getOSReleaseValue("ID");
		j_res["os_version"] = getOSReleaseValue("VERSION");
		return j_res;
	}
	else if(cmd=="status")
	{
		// Live metrics, in bytes. 0 means unknown.
		// MemAvailable (not MemFree) : kernel estimate of allocatable memory, includes reclaimable cache
		j_res["ram_total"] = getMemInfoValue("MemTotal");
		j_res["ram_free"] = getMemInfoValue("MemAvailable");

		struct statvfs st;
		if(statvfs("/", &st)==0)
		{
			j_res["disk_total"] = (unsigned long long)st.f_blocks * st.f_frsize;
			j_res["disk_free"] = (unsigned long long)st.f_bavail * st.f_frsize; // available to unprivileged users
		}
		else
		{
			j_res["disk_total"] = 0;
			j_res["disk_free"] = 0;
		}

		return j_res;
	}

	throw excpt::API("Unknown command « " + cmd + " » in module « system »");
}

}


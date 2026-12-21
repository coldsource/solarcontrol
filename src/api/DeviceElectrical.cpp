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

#include <api/DeviceElectrical.hpp>
#include <configuration/Json.hpp>
#include <device/Devices.hpp>
#include <device/DeviceFactory.hpp>
#include <device/electrical/Electrical.hpp>
#include <device/electrical/OnOff.hpp>
#include <websocket/SolarControl.hpp>
#include <excpt/API.hpp>

using namespace std;
using nlohmann::json;
using device::Devices;

namespace api
{

json DeviceElectrical::HandleMessage(const string &cmd, const configuration::Json &j_params)
{
	json j_res;

	Devices devices;

	if(cmd=="set")
	{
		int device_id =j_params.GetInt("device_id");
		string device_name = j_params.GetString("device_name");
		string device_type = Devices::GetByID<device::Electrical>(device_id)->GetType();
		auto device_config = j_params.GetObject("device_config");

		device::DeviceFactory::CheckConfig(device_type, device_config);

		update_device(device_id, device_name, device_config);

		devices.Reload(device_id);

		return json();
	}
	else if(cmd=="setprio")
	{
		json id_prio = j_params;
		for(auto it : id_prio.items())
		{
			int device_id = stoi(it.key());
			int prio = it.value();

			update_prio(device_id, prio);
		}

		devices.Reload();

		return json();
	}
	else if(cmd=="setenabled")
	{
		int device_id =j_params.GetInt("device_id");
		bool enabled = j_params.GetBool("enabled");

		set_enabled(device_id, enabled);
		devices.Reload(device_id);

		return json();
	}
	else if(cmd=="create")
	{
		string device_name = j_params.GetString("device_name");
		string device_type = j_params.GetString("device_type");

		auto device_config = j_params.GetObject("device_config");
		device::DeviceFactory::CheckConfig(device_type, device_config);

		insert_device(device_type, device_name, device_config);

		return json();
	}
	else if(cmd=="delete")
	{
		int device_id = j_params.GetInt("device_id");

		auto dependent_device = devices.IsInUse(device_id);
		if(dependent_device)
			throw excpt::API("Device is in use by « " + dependent_device->GetName() + " »");

		devices.Delete(device_id);

		return json();
	}
	else if(cmd=="setstate")
	{
		int device_id =j_params.GetInt("device_id");
		string state = j_params.GetString("state");
		int timeout = j_params.GetInt("timeout", 0);

		if(state!="on" && state!="off" && state!="auto")
			throw excpt::API("Invalid state : « " + state + " »");

		auto device = Devices::GetByID<device::Electrical>(device_id);

		if(device->GetCategory()!=device::ONOFF)
			throw excpt::API("Could not change state on passive device");

		auto device_onoff = dynamic_pointer_cast<device::OnOff>(device);

		if(state=="auto")
			device_onoff->SetAutoState();
		else
			device_onoff->SetManualState(state=="on"?true:false, timeout);

		websocket::SolarControl::GetInstance()->NotifyAll(websocket::SolarControl::en_protocols::DEVICE);

		return json();
	}

	throw excpt::API("Unknown command « " + cmd + " » in module « deviceelectrical »");
}

}

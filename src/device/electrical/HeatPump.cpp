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

#include <device/electrical/HeatPump.hpp>
#include <device/weather/Weather.hpp>
#include <device/Devices.hpp>
#include <control/BSBLan.hpp>
#include <configuration/Json.hpp>
#include <configuration/Configuration.hpp>
#include <configuration/ConfigurationPart.hpp>
#include <excpt/BSBLan.hpp>
#include <logs/Logger.hpp>

using datetime::Timestamp;
using nlohmann::json;
using namespace std;

namespace device {

HeatPump::HeatPump(int id):
Temperature(id),
update_interval(configuration::Configuration::FromType("solarcontrol")->GetTime("heatpump.sync"))
{
}

void HeatPump::CheckConfig(const configuration::Json &conf)
{
	conf.Check("temperature_offset_slow", "float");
	conf.Check("temperature_offset_fast", "float");
	conf.Check("temperature_eco", "float");
	conf.Check("temperature_comfort", "float");

	Temperature::CheckConfig(conf);
}

shared_ptr<Device::Configuration> HeatPump::build_config(const configuration::Json &j_config) const
{
	return make_shared<HeatPump::Configuration>(j_config);
}

HeatPump::Configuration::Configuration(const configuration::Json &config):Temperature::Configuration(config)
{
	temperature_offset_slow = config.GetFloat("temperature_offset_slow");
	temperature_offset_fast = config.GetFloat("temperature_offset_fast");
	temperature_eco = config.GetFloat("temperature_eco");
	temperature_comfort = config.GetFloat("temperature_comfort");
}

void HeatPump::Configuration::Prepare(Device *device)
{
	Temperature::Configuration::Prepare(device);

	((HeatPump *)device)->update_interval.Reset();  // Push new config now
}

bool HeatPump::temp_check_force(double current_temp, double timerange_temp) const
{
	auto labsence = get_absence();

	if(labsence->enabled)
		timerange_temp = labsence->temperature; // Use special absence temperature if absent mode is on

	return current_temp<timerange_temp;
}

bool HeatPump::temp_check_offload(double current_temp, double timerange_temp) const
{
	return current_temp<timerange_temp; // In offload mode, we ignore absent mode
}

void HeatPump::SpecificActions()
{
	// Handle other specific actions
	Temperature::SpecificActions();

	// Handle heat pump actions
	auto lconfig = get_config();
	auto labsence = get_absence();

	auto bsblan = std::dynamic_pointer_cast<control::BSBLan>(lconfig->ctrl);
	if(bsblan==nullptr)
		return; // Only special BSB Lan controller can handle these actions

	shared_ptr<Weather> ht;
	try
	{
		ht = Devices::GetByID<Weather>(lconfig->ht_device_id);
	}
	catch(exception &e)
	{
		// Associated thermometer has been removed, fallback to safe mode
		logs::Logger::Log(LOG_NOTICE, "Missing thermometer for device « " + GetName() + " »");
		return;
	}

	{
		unique_lock<recursive_mutex> llock(lock);
		if(!update_interval.Ready())
			return;
	}

	try
	{
		double ambient = ht->GetTemperature();
		bsblan->SetAmbientTemperature(ambient);

		double eco_temp = lconfig->temperature_eco;
		if(labsence->enabled)
			eco_temp = labsence->temperature; // If absent lower temperature of eco mode to avoid switch on
		bsblan->SetEcoSetPoint(eco_temp);

		// Handle special timerange data
		auto tr_data = GetCurrentTimerangeData();

		// Mode
		bool fast_mode = false;
		if(tr_data.Has("speed"))
			fast_mode = (tr_data.GetString("speed")=="fast");

		// Compute setpoint
		double setpoint = lconfig->temperature_comfort;
		if(tr_data.Has("temperature"))
			setpoint = tr_data.GetFloat("temperature");

		double temperature_offset = fast_mode ? lconfig->temperature_offset_fast : lconfig->temperature_offset_slow;

		// Build offset based setpointsetpoint
		double t = ambient + temperature_offset;
		if(t>setpoint)
			t = setpoint;
		bsblan->SetComfortSetPoint(t);
	}
	catch(excpt::BSBLan &e)
	{
		e.Log(LOG_ERR);
	}
	catch(exception &e)
	{
		logs::Logger::Log(LOG_ERR, e.what());
	}
}

}


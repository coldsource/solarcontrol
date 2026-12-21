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

#include <device/electrical/OnOff.hpp>
#include <control/OnOffFactory.hpp>
#include <control/OnOff.hpp>
#include <sensor/sw/Factory.hpp>
#include <sensor/sw/Switch.hpp>
#include <sensor/meter/Factory.hpp>
#include <sensor/meter/Meter.hpp>
#include <device/electrical/Controller.hpp>
#include <device/electrical/Battery.hpp>
#include <device/Devices.hpp>
#include <configuration/Json.hpp>
#include <logs/State.hpp>
#include <logs/Logger.hpp>
#include <nlohmann/json.hpp>
#include <excpt/Context.hpp>
#include <excpt/Config.hpp>

using namespace std;
using datetime::Timestamp;
using control::OnOffFactory;
using device::Controller;
using device::Battery;
using nlohmann::json;

namespace device {

void OnOff::CheckConfig(const configuration::Json &conf)
{
	Electrical::CheckConfig(conf);

	if(conf.Has("control"))
	{
		conf.Check("control", "object");

		sensor::sw::Factory::CheckConfig(conf.GetObject("control"));
		OnOffFactory::CheckConfig(conf.GetObject("control"));
	}

	conf.Check("prio", "int"); // Prio is mandatory for all onoff devices
	conf.Check("expected_consumption", "int", false);

	if(conf.Has("battery"))
	{
		auto battery = conf.GetObject("battery");
		battery.Check("enabled", "bool");
		battery.Check("controller_id", "int");

		int controller_id = battery.GetInt("controller_id");
		if(controller_id!=0)
		{
			try
			{
				Devices::GetByID<Controller>(controller_id); // Check device exists
			}
			catch(exception &e)
			{
				throw excpt::Config("Invalid controller device", "controller_id");
			}
		}
	}
}

OnOff::Configuration::Configuration(const configuration::Json &config):Electrical::Configuration(config)
{
	prio = config.GetInt("prio");
	expected_consumption = config.GetInt("expected_consumption", 0);


	if(config.Has("control"))
	{
		ctrl = OnOffFactory::GetFromConfig(config.GetObject("control")); // Init control from config
		add_sensor<sensor::sw::Factory>("switch", config.GetObject("control"));

		if(!config.Has("meter")) // Device has no dedicated meter, control will be used
			add_sensor<sensor::meter::Factory>("meter", config.GetObject("control")); // Fallback on control for metering also
	}
	else
		ctrl = nullptr; // No control on this device

	if(config.Has("battery"))
	{
		auto battery = config.GetObject("battery");
		battery_enabled = battery.GetBool("enabled");
		battery_controller_id = battery.GetInt("controller_id");
	}
}

void OnOff::state_restore(const  configuration::Json &last_state)
{
	manual = last_state.GetBool("manual", false);
	state = last_state.GetBool("state", false);

	Electrical::state_restore(last_state);
}

configuration::Json OnOff::state_backup()
{
	auto backup = Electrical::state_backup();

	backup.Set("manual", manual);
	backup.Set("state", state);

	return backup;
}

void OnOff::clock(bool new_state)
{
	try
	{
		// Internal function to handle Clock In/Out and last_on/last_off

		if(new_state==state)
			return; // Nothing to do already in current state

		if(new_state)
			on_history.ClockIn();
		else
			on_history.ClockOut();

		if(new_state)
			last_on = Timestamp(TS_MONOTONIC);
		else
			last_off = Timestamp(TS_MONOTONIC);
	}
	catch(...) {} // Ignore clock in/out exception
}

void OnOff::SetState(bool new_state)
{
	auto lconfig = get_config();
	excpt::Context ctx("device", "In device « " + GetName() + " »", {{"device_id", GetID()}});

	std::shared_ptr<control::OnOff> ctrl;
	{
		lock_guard<recursive_mutex> llock(lock);

		if(lconfig->ctrl==nullptr)
			return; // No controller

		ctrl = lconfig->ctrl;
	}

	// Network I/O outside lock, this may block up to http.timeout
	// May throw, in which case device state is left unchanged
	ctrl->Switch(new_state);

	{
		lock_guard<recursive_mutex> llock(lock);

		clock(new_state);

		state = new_state;
	}

	logs::State::LogStateChange(GetID(), logs::State::en_mode::automatic, new_state);
}

void OnOff::SetManualState(bool new_state, int timeout)
{
	excpt::Context ctx("device", "In device « " + GetName() + " »", {{"device_id", GetID()}});
	auto lconfig = get_config();

	std::shared_ptr<control::OnOff> ctrl;
	{
		lock_guard<recursive_mutex> llock(lock);

		if(lconfig->ctrl==nullptr)
			return; // No controller

		ctrl = lconfig->ctrl;
	}

	// Network I/O outside lock
	ctrl->Switch(new_state);

	{
		lock_guard<recursive_mutex> llock(lock);

		clock(new_state);

		manual = true;
		manual_timeout = timeout;
		last_manual = Timestamp(TS_MONOTONIC);

		state = new_state;
	}

	logs::State::LogStateChange(GetID(), logs::State::en_mode::manual, new_state);
}

void OnOff::SetAutoState()
{
	manual = false;
	manual_timeout = 0;

	logs::State::LogModeChange(GetID(), logs::State::en_mode::automatic);
}

double OnOff::GetExpectedConsumption() const
{
	if(GetState() && IsMetered())
		return GetPower(); // If device is on and is metered, we take the real consumption

	return get_config()->expected_consumption; // Take estimated consumption
}

bool OnOff::IsOnBattery() const
{
	auto lconfig = get_config();

	if(!lconfig->battery_enabled)
		return false; // Device is never on battery

	auto battery = Devices::GetByID<Battery>(DEVICE_ID_BATTERY);
	if(!battery->IsOn())
		return false; // Device may be on battery, but anyway battery is disabled or in GRID mode

	// Device is not controlled, so always on battery
	if(lconfig->battery_controller_id==0)
		return true;

	// Device is controlled, check controller state to determine if it's on battery or grid
	try
	{
		shared_ptr<Controller> controller = Devices::GetByID<Controller>(lconfig->battery_controller_id);
		return controller->IsOnBattery();
	}
	catch(exception &e)
	{
		// Associated controller has been removed, fallback to safe mode
		logs::Logger::Log(LOG_NOTICE, "Missing battery controller for device « " + GetName() + " », forcing device to grid");
		return false;
	}
}

void OnOff::sensor_changed(const sensor::Sensor *sensor)
{
	const string name = sensor->GetName();
	if(name=="switch")
	{
		auto sw = ((sensor::sw::Switch *)sensor);
		bool new_state = sw->GetState();

		if(sw->IsManual())
			manual = true;

		state = new_state;
	}
	else
		Electrical::sensor_changed(sensor);
}

datetime::Timestamp OnOff::GetLastOn() const
{
	lock_guard<recursive_mutex> llock(lock); // Complex variables are accessed locked
	return last_on;
}

datetime::Timestamp OnOff::GetLastOff() const
{
	lock_guard<recursive_mutex> llock(lock); // Complex variables are accessed locked
	return last_off;
}

datetime::Timestamp OnOff::GetLastManual() const
{
	lock_guard<recursive_mutex> llock(lock); // Complex variables are accessed locked
	return last_manual;
}

unsigned long OnOff::GetOnHistoryTotalForLast(unsigned long nseconds) const
{
	lock_guard<recursive_mutex> llock(lock); // Complex variables are accessed locked
	return on_history.GetTotalForLast(nseconds);
}

nlohmann::json OnOff::ToJson() const
{
	auto j_device = Electrical::ToJson();

	j_device["state"] = GetState();
	j_device["manual"] = IsManual();
	j_device["on_battery"] = IsOnBattery();
	j_device["manual_timeout"] = (int)manual_timeout;
	if(manual_timeout!=0)
	{
		Timestamp now(TS_MONOTONIC);
		j_device["manual_elapsed"] = (now - GetLastManual());
	}

	return j_device;
}

void OnOff::SpecificActions()
{
	if(manual_timeout==0)
		return; // No manual state pending

	lock_guard<recursive_mutex> llock(lock);

	Timestamp now(TS_MONOTONIC);
	if(now - last_manual >= manual_timeout)
		return SetAutoState(); // Device is manual for a specific duration, time to switch back to auto state

	// Nothing to do yet
}

bool OnOff::Depends(int device_id) const
{
	auto lconfig = get_config();
	return (lconfig->battery_enabled && device_id==lconfig->battery_controller_id);
}

}

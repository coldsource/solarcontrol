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

#include <configuration/ConfigurationSolarControl.hpp>
#include <configuration/Configuration.hpp>

using namespace std;

namespace configuration
{

static auto init = Configuration::GetInstance()->RegisterConfig(make_shared<ConfigurationSolarControl>());

ConfigurationSolarControl::ConfigurationSolarControl(void)
{
	// Load default configuration
	entries["core.history.maxdays"] = "30";
	entries["core.history.sync"] = "30m";
	entries["mqtt.id"] = "solarcontrol";
	entries["mqtt.host"] = "127.0.0.1";
	entries["mqtt.port"] = "1883";
	entries["http.timeout"] = "5s";
	entries["sql.host"] = "127.0.0.1";
	entries["sql.user"] = "";
	entries["sql.password"] = "";
	entries["sql.database"] = "sol";
	entries["display.lcd.path"] = "/dev/i2c-1";
	entries["display.lcd.address"] = "0x27";
	entries["display.lcd.linesize"] = "20";
	entries["display.lcd.enable"] = "no";
	entries["display.lcd.debug"] = "no";
	entries["heatpump.sync"] = "1m";
}

ConfigurationSolarControl::~ConfigurationSolarControl(void)
{
}

void ConfigurationSolarControl::Check(void) const
{
	check_int_entry("core.history.maxdays", false);
	check_time_entry("core.history.sync");
	check_int_entry("mqtt.port");
	check_time_entry("http.timeout");
	check_int_entry("display.lcd.linesize");
	check_bool_entry("display.lcd.enable");
	check_bool_entry("display.lcd.debug");
	check_time_entry("heatpump.sync");
}

}

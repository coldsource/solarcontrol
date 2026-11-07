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

#include <datetime/HourMinuteSecond.hpp>

#include <stdexcept>

using namespace std;

namespace datetime {

const regex HourMinuteSecond::hms("^([0-9]{1,2}):([0-9]{1,2}):([0-9]{1,2})$");

HourMinuteSecond::HourMinuteSecond(const string &s)
{
	smatch matches;

	if(!regex_search(s, matches, hms))
		throw invalid_argument("Invalid hour:minute:second format : « " + s + " »");

	hour = stoi(matches[1]);
	minute = stoi(matches[2]);
	second = stoi(matches[3]);

	if(hour>23 || minute>59 || second>59)
		throw invalid_argument("Invalid time : « " + s + " »");
}

HourMinuteSecond::HourMinuteSecond()
{
	hour = 0;
	minute = 0;
	second = 0;
}

bool HourMinuteSecond::operator<(const HourMinuteSecond &right)
{
	if(hour < right.hour)
		return true;
	else if(hour > right.hour)
		return false;

	if(minute < right.minute)
		return true;
	else if(minute > right.minute)
		return false;

	if(second < right.second)
		return true;
	else if(second > right.second)
		return false;

	return false;
}

}

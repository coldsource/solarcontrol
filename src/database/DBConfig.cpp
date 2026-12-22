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

#include <database/DBConfig.hpp>
#include <database/DB.hpp>
#include <configuration/Configuration.hpp>
#include <configuration/ConfigurationPart.hpp>
#include <logs/Logger.hpp>

using namespace std;

namespace database {

unique_ptr<DBConfig> DBConfig::instance;

DBConfig *DBConfig::GetInstance()
{
	if(instance == nullptr)
		instance = make_unique<DBConfig>();
	
	return instance.get();
}

bool DBConfig::RegisterTables(map<string, string> &tables_def, map<string, vector<string>> &tables_data_def)
{
	// Merge new tables in existing scheme
	for(auto it = tables_def.begin(); it!=tables_def.end(); ++it)
		tables[it->first] = it->second;

	// Merge new tables data in existing scheme
	for(auto it = tables_data_def.begin(); it!=tables_data_def.end(); ++it)
		tables_data[it->first] = it->second;

	return true;
}

void DBConfig::InitTables()
{
	string database = configuration::Configuration::FromType("solarcontrol")->Get("sql.database");

	// Init tables
	DB db;
	for(auto it_table=tables.begin();it_table!=tables.end();++it_table)
	{
		auto res = db.Query(
			"SELECT table_comment FROM INFORMATION_SCHEMA.TABLES WHERE table_schema=%s AND table_name=%s"_sql<<database<<it_table->first
		);

		if(!res.FetchRow())
		{
			logs::Logger::Log(LOG_NOTICE, "Table " + it_table->first + " does not exists, creating it...");

			db.Query(it_table->second);

			// Insert data in newly created table
			if(tables_data.contains(it_table->first))
			{
				logs::Logger::Log(LOG_NOTICE, "Populating table " + it_table->first);

				for(auto statement : tables_data[it_table->first])
					db.Query(statement);
			}
		}
	}
}

}

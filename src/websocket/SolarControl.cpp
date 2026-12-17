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

#include <websocket/SolarControl.hpp>
#include <database/DB.hpp>
#include <energy/GlobalMeter.hpp>
#include <device/Devices.hpp>
#include <device/Device.hpp>
#include <configuration/Configuration.hpp>
#include <configuration/ConfigurationPart.hpp>
#include <thread/Stats.hpp>
#include <logs/Logger.hpp>
#include <nlohmann/json.hpp>

#include <map>

using namespace std;
using nlohmann::json;

namespace websocket
{

SolarControl *SolarControl::instance = 0;

SolarControl::SolarControl(): Server()
{
	instance = this;
}

SolarControl::~SolarControl()
{

}

void SolarControl::NotifyAll(unsigned int protocol)
{
	notify_all(protocol);
}

map<string, unsigned int> SolarControl::get_protocols()
{
	map<string, unsigned int> protocols;
	protocols["api"] = en_protocols::API;
	protocols["meter"] = en_protocols::METER;
	protocols["device"] = en_protocols::DEVICE;
	protocols["config"] = en_protocols::CONFIG;
	protocols["stats"] = en_protocols::STATS;
	return protocols;
}

void SolarControl::context_creation(struct lws_context_creation_info *info)
{
	info->server_string = "SolarControl websockets server";
}

void SolarControl::start_thread(void)
{
	database::DB::StartThread();
}

void SolarControl::stop_thread(void)
{
	database::DB::StopThread();
}

void SolarControl::shutdown(void)
{
	reap_orphaned(true); // Force waiting all left contexts
}

void SolarControl::reap_orphaned(bool wait)
{
	// Accessed unlocked since only current thread uses it
	for(auto it = orphaned_contexts.begin(); it!=orphaned_contexts.end();)
	{
		st_api_context *orphaned_context = *it;

		unique_lock<mutex> llock(orphaned_context->lock);
		if(!wait && orphaned_context->terminated_orphaned_workers!=orphaned_context->workers.size())
		{
			++it;
			continue;
		}

		// Wait is requested OR all threads are already dead, join them
		llock.unlock();
		for(auto &worker : orphaned_context->workers)
			worker.second.join();

		it = orphaned_contexts.erase(it);
		delete orphaned_context;
	}
}

void SolarControl::worker(struct lws *wsi, st_api_context *api_ctx, const std::string message)
{
	database::DB::StartThread();

	string response = "";

	try
	{
		if(message!="")
			response = instance->dispatcher.Dispatch(message); // Callback with no message, skip
	}
	catch(exception &e)
	{
		logs::Logger::Log(LOG_ERR, e.what());
	}

	database::DB::StopThread();

	if(instance->IsCancelling())
		return; // Shutdown in progress, we are waited and must be joined

	unique_lock<mutex> llock(api_ctx->lock);

	if(api_ctx->is_orphaned)
	{
		// We are in an orphaned context, nothing to do : just signal we are done
		api_ctx->terminated_orphaned_workers++;
		return;
	}

	// Find and remove ourselves from workers map
	auto it = api_ctx->workers.find(this_thread::get_id());
	std::thread current_thread = std::move(it->second);
	api_ctx->workers.erase(it);

	// Queue response + current thread and signal we are ready to send
	api_ctx->responses.push({response, std::move(current_thread)});
	instance->callback_on_writable(wsi);
}

void *SolarControl::lws_callback_established(struct lws * /* wsi */, unsigned int protocol)
{
	if(protocol==API)
		return new st_api_context();

	if(protocol==DEVICE || protocol==METER || protocol==CONFIG || protocol==STATS)
		NotifyAll(protocol);

	return 0;
}

void SolarControl::lws_callback_closed(struct lws * /* wsi */, unsigned int protocol, void *user_data)
{
	// Clean orphaned contexts
	reap_orphaned();

	if(protocol==API)
	{
		st_api_context *api_ctx = (st_api_context *)user_data;

		unique_lock<mutex> llock(api_ctx->lock);

		// Clean remaining (unsent) responses
		while(api_ctx->responses.size() > 0)
		{
			auto response = std::move(api_ctx->responses.front());
			response.worker.join();
			api_ctx->responses.pop();
		}

		if(api_ctx->workers.size()==0)
		{
			// No workers running, we can remove context and cleanly terminate connection
			llock.unlock(); // Unlock before removing context
			delete api_ctx;
			return;
		}

		// Workers still running
		api_ctx->is_orphaned = true;
		orphaned_contexts.insert(api_ctx); // Accessed unlocked since only current thread uses it
	}
}

void SolarControl::lws_callback_receive(struct lws *wsi, unsigned int protocol, const std::string &message, void *user_data)
{
	if(protocol==API)
	{
		st_api_context *api_ctx = (st_api_context *)user_data;

		unique_lock<mutex> llock(api_ctx->lock);
		std::thread worker_thread(worker, wsi, api_ctx, message);
		api_ctx->workers.insert(std::pair<std::thread::id, std::thread>(worker_thread.get_id(), std::move(worker_thread)));
	}
}

std::string SolarControl::lws_callback_server_writeable(struct lws *wsi, unsigned int protocol, void *user_data)
{
	if(protocol==API)
	{
		st_api_context *api_ctx = (st_api_context *)user_data;

		unique_lock<mutex> llock(api_ctx->lock);

		if(api_ctx->responses.size()==0)
			return ""; // Spurious call

		// Fetch one response from queue
		auto response = std::move(api_ctx->responses.front());
		api_ctx->responses.pop();

		response.worker.join();

		if(api_ctx->responses.size()>0) // Reponses still left
			callback_on_writable(wsi);

		return response.content;
	}
	else if(protocol==METER)
		return string(energy::GlobalMeter::GetInstance()->ToJson().dump());
	else if(protocol==DEVICE)
	{
		json j_devices = json::array();

		for(auto device : device::Devices::Get<device::Device>())
			j_devices.push_back(device->ToJson());

		return string(j_devices.dump());
	}
	else if(protocol==CONFIG)
	{
		map<string, configuration::ConfigurationPart *> config_modules;
		config_modules["energy"] = configuration::Configuration::FromType("energy");
		config_modules["control"] = configuration::Configuration::FromType("control");

		json j_config = json::object();
		json j_config_master = json::object();
		for(auto config_module: config_modules)
		{
			json j_config_module = json::object();
			json j_config_module_master = json::object();
			auto backup = config_module.second->GetBackup("master");
			for(auto entry : config_module.second->GetAll())
			{
				j_config_module[entry.first] = entry.second;
				j_config_module_master[entry.first] = backup[entry.first];
			}

			j_config[config_module.first] = j_config_module;
			j_config_master[config_module.first] = j_config_module_master;
		}

		json j_res = json::object();
		j_res["master"] = j_config_master;
		j_res["current"] = j_config;

		return string(j_res.dump());
	}
	else if(protocol==STATS)
	{
		return string(::thread::Stats::GetInstance()->ToJson().dump());
	}

	return "";
}

}

#include "stream-monitor-plugin.hpp"
#include "ui/stream-monitor-dock.hpp"
#include <obs.h>
#include <obs-frontend-api.h>
#include <QWidget>
#include <obs-module.h>

#include "plugin-support.h"

StreamMonitorPlugin* StreamMonitorPlugin::s_instance = nullptr;
bool StreamMonitorPlugin::s_quitting = false;
bool StreamMonitorPlugin::s_event_callback_registered = false;

// C interface functions for plugin-main.c
extern "C" {
    bool stream_monitor_plugin_load(void);
    void stream_monitor_plugin_unload(void);
}

StreamMonitorPlugin* StreamMonitorPlugin::instance() {
    if (!s_instance) {
        s_instance = new StreamMonitorPlugin();
    }
    return s_instance;
}

bool StreamMonitorPlugin::isQuitting() {
    return s_quitting;
}

void StreamMonitorPlugin::frontendEventCallback(obs_frontend_event event, void* /*param*/) {
    if (event == OBS_FRONTEND_EVENT_EXIT) {
        s_quitting = true;
        obs_log(LOG_INFO, "Stream Monitor: frontend EXIT event received; marking quitting=true");
        // Optionally deregister immediately to avoid further callbacks
        if (s_event_callback_registered) {
            obs_frontend_remove_event_callback(StreamMonitorPlugin::frontendEventCallback, nullptr);
            s_event_callback_registered = false;
            obs_log(LOG_INFO, "Stream Monitor: frontend event callback removed at EXIT event");
        }
        // Proactively shutdown dock and video resources before OBS tears down graphics/UI
        if (s_instance && s_instance->dock_widget) {
            s_instance->dock_widget->shutdown();
        }
    }
}

bool StreamMonitorPlugin::load() {
    obs_log(LOG_INFO, "Loading Stream Monitor Dock plugin");
    
    // Create the dock widget
    if (!dock_widget) {
        dock_widget = new StreamMonitorDock();
    }
    
    // Register the dock with OBS frontend
    obs_frontend_add_dock_by_id("stream_monitor_dock", 
                                obs_module_text("StreamMonitor.DockTitle"),
                                dock_widget);
    
    // Observe frontend events to detect shutdown
    obs_frontend_add_event_callback(StreamMonitorPlugin::frontendEventCallback, nullptr);
    s_event_callback_registered = true;
    obs_log(LOG_INFO, "Stream Monitor: frontend event callback registered");
    
    obs_log(LOG_INFO, "Stream Monitor Dock plugin loaded successfully");
    return true;
}

void StreamMonitorPlugin::unload() {
    obs_log(LOG_INFO, "Unloading Stream Monitor Dock plugin");
    
    // Unregister event callback
    if (!s_quitting && s_event_callback_registered) {
        obs_frontend_remove_event_callback(StreamMonitorPlugin::frontendEventCallback, nullptr);
        s_event_callback_registered = false;
        obs_log(LOG_INFO, "Stream Monitor: frontend event callback removed at unload");
    }
    
    if (dock_widget) {
        // Ensure resources are freed synchronously
        dock_widget->shutdown();
        delete dock_widget;
        dock_widget = nullptr;
    }
    
    if (s_instance) {
        delete s_instance;
        s_instance = nullptr;
    }
}



// C interface implementations
extern "C" {
    bool stream_monitor_plugin_load(void) {
        StreamMonitorPlugin* plugin = StreamMonitorPlugin::instance();
        return plugin->load();
    }
    
    void stream_monitor_plugin_unload(void) {
        StreamMonitorPlugin* plugin = StreamMonitorPlugin::instance();
        if (plugin) {
            plugin->unload();
        }
    }
}

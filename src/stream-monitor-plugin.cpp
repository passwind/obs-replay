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
    obs_log(LOG_INFO, "[obs-replay] Frontend event received: %d, quitting=%s, callback_registered=%s",
            (int)event, s_quitting ? "true" : "false", s_event_callback_registered ? "true" : "false");
    if (event == OBS_FRONTEND_EVENT_EXIT) {
        s_quitting = true;
        obs_log(LOG_INFO, "[obs-replay] Handling EXIT: set quitting=true");
        // Proactively deregister immediately to avoid further callbacks
        if (s_event_callback_registered) {
            obs_log(LOG_INFO, "[obs-replay] Removing frontend event callback at EXIT...");
            obs_frontend_remove_event_callback(StreamMonitorPlugin::frontendEventCallback, nullptr);
            s_event_callback_registered = false;
            obs_log(LOG_INFO, "[obs-replay] Frontend event callback removed at EXIT");
        }
        // Proactively shutdown dock and video resources before OBS tears down graphics/UI
        if (s_instance && s_instance->dock_widget) {
            obs_log(LOG_INFO, "[obs-replay] Calling dock_widget->shutdown() at EXIT, ptr=%p", (void*)s_instance->dock_widget);
            s_instance->dock_widget->shutdown();
            obs_log(LOG_INFO, "[obs-replay] dock_widget shutdown completed at EXIT");
        } else {
            obs_log(LOG_INFO, "[obs-replay] No dock_widget present at EXIT (instance=%p)", (void*)s_instance);
        }
    }
}

bool StreamMonitorPlugin::load() {
    obs_log(LOG_INFO, "[obs-replay] Loading Stream Monitor Dock plugin");
    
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
    obs_log(LOG_INFO, "[obs-replay] frontend event callback registered");
    
    obs_log(LOG_INFO, "[obs-replay] Stream Monitor Dock plugin loaded successfully");
    return true;
}

void StreamMonitorPlugin::unload() {
    obs_log(LOG_INFO, "[obs-replay] Unloading Stream Monitor Dock plugin (quitting=%s, callback_registered=%s, instance=%p, dock=%p)",
            s_quitting ? "true" : "false", s_event_callback_registered ? "true" : "false",
            (void*)s_instance, (void*)dock_widget);
    
    // Unregister event callback
    if (!s_quitting && s_event_callback_registered) {
        obs_log(LOG_INFO, "[obs-replay] Removing frontend event callback at unload...");
        obs_frontend_remove_event_callback(StreamMonitorPlugin::frontendEventCallback, nullptr);
        s_event_callback_registered = false;
        obs_log(LOG_INFO, "[obs-replay] Frontend event callback removed at unload");
    }
    
    if (dock_widget) {
        obs_log(LOG_INFO, "[obs-replay] Dock present at unload, calling shutdown (ptr=%p)", (void*)dock_widget);
        // Ensure resources are freed synchronously
        dock_widget->shutdown();
        obs_log(LOG_INFO, "[obs-replay] Deleting dock_widget after shutdown");
        delete dock_widget;
        dock_widget = nullptr;
        obs_log(LOG_INFO, "[obs-replay] dock_widget deleted and nulled");
    } else {
        obs_log(LOG_INFO, "[obs-replay] No dock_widget to delete at unload");
    }
    
    if (s_instance) {
        obs_log(LOG_INFO, "[obs-replay] Deleting plugin instance ptr=%p", (void*)s_instance);
        delete s_instance;
        s_instance = nullptr;
        obs_log(LOG_INFO, "[obs-replay] plugin instance deleted and nulled");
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

#include "stream-monitor-plugin.hpp"
#include "ui/stream-monitor-dock.hpp"
#include <obs.h>
#include <obs-frontend-api.h>
#include <QWidget>
#include <obs-module.h>

#include "plugin-support.h"

StreamMonitorPlugin* StreamMonitorPlugin::s_instance = nullptr;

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
    
    obs_log(LOG_INFO, "Stream Monitor Dock plugin loaded successfully");
    return true;
}

void StreamMonitorPlugin::unload() {
    obs_log(LOG_INFO, "Unloading Stream Monitor Dock plugin");
    
    if (dock_widget) {
        dock_widget->deleteLater();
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

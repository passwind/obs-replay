#pragma once

#include <obs.h>
#include <obs-frontend-api.h>

class QWidget;
class StreamMonitorDock;

/**
 * Main plugin class for OBS Stream Monitor Dock
 * Manages plugin lifecycle and dock registration
 */
class StreamMonitorPlugin {
public:
    static StreamMonitorPlugin* instance();
    
    bool load();
    void unload();
    
    StreamMonitorDock* getDock() const { return dock_widget; }

    // Frontend shutdown state
    static bool isQuitting();
    static void frontendEventCallback(obs_frontend_event event, void* param);
    
private:
    StreamMonitorPlugin() = default;
    ~StreamMonitorPlugin() = default;
    
    static StreamMonitorPlugin* s_instance;
    static bool s_quitting;
    static bool s_event_callback_registered;
    StreamMonitorDock* dock_widget = nullptr;
};

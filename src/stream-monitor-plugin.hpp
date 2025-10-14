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
    
private:
    StreamMonitorPlugin() = default;
    ~StreamMonitorPlugin() = default;
    
    static StreamMonitorPlugin* s_instance;
    StreamMonitorDock* dock_widget = nullptr;
};

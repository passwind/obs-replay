#pragma once

#include <QDockWidget>

// Minimize heavy Qt includes: forward-declare widgets and layouts used as pointers
class QWidget;
class QVBoxLayout;
class QHBoxLayout;
class QPushButton;
class QTimer;
class QLabel;
class QComboBox;

class VideoPreviewWidget;
class OverlayManager;
class ConfigDialog;

/**
 * Main dock widget for the Stream Monitor plugin
 * Contains video preview and overlay management controls
 */
class StreamMonitorDock : public QDockWidget {
    Q_OBJECT
    
public:
    explicit StreamMonitorDock(QWidget* parent = nullptr);
    ~StreamMonitorDock();
    void shutdown();
    
private slots:
    void onConfigButtonClicked();
    void onRefreshTimer();
    void updateStreamStatus();
    void onSourceSelectionChanged();
    
private:
    VideoPreviewWidget* video_widget;
    OverlayManager* overlay_manager;
    ConfigDialog* config_dialog;
    
    QWidget* central_widget;
    QVBoxLayout* main_layout;
    QHBoxLayout* controls_layout;
    
    QPushButton* config_button;
    QPushButton* refresh_button;
    QLabel* status_label;
    QComboBox* source_combo;
    
    QTimer* status_timer;
    
    void setupUI();
    void setupConnections();
    void updateSourceList();
    void updateStatusDisplay();
};

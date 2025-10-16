#pragma once

#include <cstdint>
#include <QtWidgets/QWidget>

class OverlayManager;
class QPainter;
class QTimer;

class VideoPreviewWidget : public QWidget {
    Q_OBJECT

public:
    explicit VideoPreviewWidget(QWidget* parent = nullptr);
    ~VideoPreviewWidget();
    // Proactive cleanup to be called during OBS EXIT before Qt event loop stops
    void shutdown();

    void setOverlayManager(OverlayManager* manager);
    void setRefreshRate(int fps);
    void refreshVideo();
    void setSourceByName(const char* sourceName);  // Set specific source by name (including hidden)

protected:
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void showEvent(QShowEvent* event) override;
    void hideEvent(QHideEvent* event) override;

private slots:

private:
    // OBS display management
    void createDisplay();
    void destroyDisplay();
    static void drawCallback(void* param, uint32_t cx, uint32_t cy);
    void renderScene(uint32_t cx, uint32_t cy);
    
    // Helper functions
    struct obs_source* getCurrentProgramSource();
    struct obs_source* getSourceByNameIncludingHidden(const char* name);
    void updateVideoInfo();
    void renderOverlays(QPainter* painter);

    // UI components
    OverlayManager* overlay_manager;
    QTimer* refresh_timer;
    
    // OBS display
    struct obs_display* obs_display;
    bool display_created;
    bool shutting_down;
    
    // Video source
    struct obs_source* program_source;
    bool is_showing_hidden_source;  // Track if we're showing a hidden source
    
    // Display properties
    uint32_t display_width;
    uint32_t display_height;
};

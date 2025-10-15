#pragma once

#include <QWidget>
#include <QTimer>
#include <QImage>
#include <QMutex>
#include <obs.h>
#include <graphics/graphics.h>

class OverlayManager;
class QPainter;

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
    obs_source_t* getCurrentProgramSource();
    void updateVideoInfo();
    void renderOverlays(QPainter* painter);

    // UI components
    OverlayManager* overlay_manager;
    QTimer* refresh_timer;
    
    // OBS display
    obs_display_t* obs_display;
    bool display_created;
    
    // Video source
    obs_source_t* program_source;
    
    // Display properties
    uint32_t display_width;
    uint32_t display_height;
};

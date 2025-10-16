#pragma once

#include <QtWidgets/QDialog>
#include <QtGui/QColor>
#include <QtCore/QString>

// Forward declarations to avoid heavy includes in header
class QListWidget;
class QLineEdit;
class QSpinBox;
class QPushButton;
class QCheckBox;
class QComboBox;
class QVBoxLayout;
class QHBoxLayout;
class QFormLayout;
class QGroupBox;

class OverlayManager;

/**
 * Configuration dialog for managing overlay settings
 * Allows users to add, remove, and modify overlay items
 */
class ConfigDialog : public QDialog {
    Q_OBJECT
    
public:
    explicit ConfigDialog(OverlayManager* manager, QWidget* parent = nullptr);
    ~ConfigDialog();
    
private slots:
    void onAddOverlay();
    void onRemoveOverlay();
    void onOverlaySelectionChanged();
    void onApplyChanges();
    void onResetToDefaults();
    void onColorButtonClicked();
    void onOverlayDataChanged();
    
private:
    OverlayManager* overlay_manager;
    
    // UI elements
    QListWidget* overlay_list;
    QLineEdit* id_edit;
    QLineEdit* content_edit;
    // Type and source fields
    class QComboBox* type_combo;
    QLineEdit* source_name_edit;
    QSpinBox* rect_x_spin;
    QSpinBox* rect_y_spin;
    QSpinBox* rect_w_spin;
    QSpinBox* rect_h_spin;
    QSpinBox* position_x_spin;
    QSpinBox* position_y_spin;
    QSpinBox* font_size_spin;
    QPushButton* color_button;
    QCheckBox* visible_checkbox;
    
    QPushButton* add_button;
    QPushButton* remove_button;
    QPushButton* apply_button;
    QPushButton* reset_button;
    QPushButton* close_button;
    
    QColor current_color;
    QString current_overlay_id;
    
    void setupUI();
    void setupConnections();
    void updateOverlayList();
    void updateOverlayDetails();
    void applyOverlayChanges();
    void clearOverlayDetails();
    void updateColorButton();
};

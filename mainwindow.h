#pragma once

#include "apiclient.h"
#include "appliancemodel.h"

#include <QMainWindow>
#include <QVector>

class QAction;
class QComboBox;
class QLabel;
class QLineEdit;
class QStandardItemModel;
class QTableView;
class QButtonGroup;
class QFrame;
class QPushButton;
class QVariantAnimation;
class QStackedWidget;
class QTimer;

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(const QString &serverUrl, QWidget *parent = nullptr);

    /// Invoked once after the first load attempt finishes (success or failure).
    void onFirstLoadFinished(std::function<void()> fn) { m_firstLoadDone = std::move(fn); }
    void showPage(int index);
    /// Drops loaded data and stops refreshing; call reload() after signing in again.
    void lock();
    void unlock();
    void setSidebarCollapsed(bool collapsed, bool manual = true);
    bool sidebarCollapsed() const { return m_collapsed; }
    int itemCount() const { return m_model->rowCount(); }

protected:
    void resizeEvent(QResizeEvent *event) override;

signals:
    void signOutRequested();

private:
    struct SideButton { QPushButton *button; QString glyph; QString text; };
    void applySidebarState();
    QWidget *buildSidebar();
    QWidget *buildDashboard();
    QWidget *buildInventory();
    QWidget *buildPackages();
    void buildActions();

    void reload();
    void finishLoad();
    void refreshDashboard();
    void refreshPackages();
    void setBanner(const QString &message);

    int selectedId() const;
    const Appliance *selectedAppliance() const;
    const Appliance *applianceById(int id) const;
    void updateActions();

    void addItem();
    void showDetails(const Appliance &item);
    void showDetailsForSelection();
    void sellSelected();
    void reportDamage();
    void changePhoto();
    void deleteSelected();
    void exportCsv();
    void openSettings();
    void openPackage(const QModelIndex &index);
    void runAction(const Appliance &item, int action);

    void report(const QString &error, const QString &success);

    ApiClient m_api;
    ApplianceModel *m_model;
    ApplianceFilterProxy *m_proxy;
    QTableView *m_table = nullptr;
    QStackedWidget *m_stack = nullptr;
    QButtonGroup *m_navGroup = nullptr;
    QFrame *m_sidebar = nullptr;
    QPushButton *m_toggleBtn = nullptr;
    QLabel *m_brand = nullptr;
    QVariantAnimation *m_sidebarAnim = nullptr;
    QVector<SideButton> m_sideButtons;
    QVector<QLabel *> m_collapsibleLabels;
    bool m_collapsed = false;
    bool m_autoCollapsed = false;
    QLineEdit *m_search = nullptr;
    QComboBox *m_filter = nullptr;
    QLabel *m_banner = nullptr;
    QLabel *m_connection = nullptr;
    QLabel *m_count = nullptr;
    QTimer *m_timer = nullptr;

    QLabel *m_cardStock = nullptr;
    QLabel *m_cardSold = nullptr;
    QLabel *m_cardDamaged = nullptr;
    QLabel *m_cardPackages = nullptr;
    QLabel *m_cardTotal = nullptr;
    QTableView *m_categoryTable = nullptr;
    QTableView *m_salesTable = nullptr;
    QStandardItemModel *m_categoryModel = nullptr;
    QStandardItemModel *m_salesModel = nullptr;

    QTableView *m_packageTable = nullptr;
    QStandardItemModel *m_packageModel = nullptr;
    QVector<Batch> m_batches;

    QAction *m_refreshAct = nullptr;
    QAction *m_addAct = nullptr;
    QAction *m_exportAct = nullptr;
    QAction *m_settingsAct = nullptr;
    QAction *m_signOutAct = nullptr;
    QAction *m_detailsAct = nullptr;
    QAction *m_sellAct = nullptr;
    QAction *m_damageAct = nullptr;
    QAction *m_photoAct = nullptr;
    QAction *m_deleteAct = nullptr;

    int m_selectAfterLoad = 0;
    int m_pending = 0;
    bool m_loadFailed = false;
    QString m_loadError;
    QVector<Appliance> m_loadedItems;
    QVector<Batch> m_loadedBatches;
    bool m_loading = false;
    std::function<void()> m_firstLoadDone;
};

#pragma once

#include <QWidget>

QT_BEGIN_NAMESPACE
namespace Ui { class MyWidget; }
QT_END_NAMESPACE

class MyWidget : public QWidget
{
    Q_OBJECT

public:
    explicit MyWidget(QWidget *parent = nullptr);
    ~MyWidget();

private slots:
    void on_btnAdd_clicked();     // 新增
    void on_btnExport_clicked();  // 匯出（getSaveFileName）
    void on_btnImport_clicked();  // 匯入（getOpenFileName）
    void on_btnQuit_clicked();    // 結束

private:
    void ensureBaseDir();               // 確保預設資料夾存在
    void setupTable();                  // 初始化表格

    bool exportToTxt(const QString &path);
    bool importFromExcelXlsx(const QString &path);
    bool importFromCsvLike(const QString &path);   // CSV / TXT 共用

private:
    Ui::MyWidget *ui;
    const QString baseDir = u8"D:/作業/Qt";        // QFileDialog 起始路徑
};

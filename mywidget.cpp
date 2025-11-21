#include "mywidget.h"
#include "ui_mywidget.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QHeaderView>
#include <QMessageBox>
#include <QRegularExpression>
#include <QTableWidgetItem>
#include <QTextStream>
#include <QFileDialog>
#include <QAxObject>
#include <QStringConverter>

MyWidget::MyWidget(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::MyWidget)
{
    ui->setupUi(this);

    ensureBaseDir();
    setupTable();

    // 保險起見，手動 connect 四顆按鈕
    connect(ui->btnAdd,    &QPushButton::clicked, this, &MyWidget::on_btnAdd_clicked);
    connect(ui->btnExport, &QPushButton::clicked, this, &MyWidget::on_btnExport_clicked);
    connect(ui->btnImport, &QPushButton::clicked, this, &MyWidget::on_btnImport_clicked);
    connect(ui->btnQuit,   &QPushButton::clicked, this, &MyWidget::on_btnQuit_clicked);
}

MyWidget::~MyWidget()
{
    delete ui;
}

void MyWidget::ensureBaseDir()
{
    QDir dir(baseDir);
    if (!dir.exists())
        dir.mkpath(".");
}

void MyWidget::setupTable()
{
    auto *t = ui->tableWidget;
    t->setColumnCount(4);

    QStringList headers = {
        QStringLiteral("學號"),
        QStringLiteral("班級"),
        QStringLiteral("姓名"),
        QStringLiteral("電話")
    };
    t->setHorizontalHeaderLabels(headers);

    t->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    t->setSelectionBehavior(QAbstractItemView::SelectRows);
    t->setEditTriggers(QAbstractItemView::NoEditTriggers);
    t->verticalHeader()->setVisible(false);
}

/* ================== 新增 ================== */
void MyWidget::on_btnAdd_clicked()
{
    QString id    = ui->lineEdit_id->text().trimmed();
    QString cls   = ui->lineEdit_class->text().trimmed();
    QString name  = ui->lineEdit_name->text().trimmed();
    QString phone = ui->lineEdit_phone->text().trimmed();

    bool allFilled =
        !id.isEmpty() &&
        !cls.isEmpty() &&
        !name.isEmpty() &&
        !phone.isEmpty();

    if (!allFilled) {
        QMessageBox::warning(this, "提醒", "四個欄位都必須填寫才能新增！");
        return;
    }

    auto *t = ui->tableWidget;
    int row = t->rowCount();
    t->insertRow(row);

    t->setItem(row, 0, new QTableWidgetItem(id));
    t->setItem(row, 1, new QTableWidgetItem(cls));
    t->setItem(row, 2, new QTableWidgetItem(name));
    t->setItem(row, 3, new QTableWidgetItem(phone));

    ui->lineEdit_id->clear();
    ui->lineEdit_class->clear();
    ui->lineEdit_name->clear();
    ui->lineEdit_phone->clear();
    ui->lineEdit_id->setFocus();
}

/* ================== 匯出 TXT（getSaveFileName） ================== */
void MyWidget::on_btnExport_clicked()
{
    ensureBaseDir();

    QString defaultPath = baseDir + "/contacts.txt";

    // ★ 作業要求：使用 QFileDialog::getSaveFileName
    QString path = QFileDialog::getSaveFileName(
        this,
        tr("匯出通訊錄"),
        defaultPath,
        tr("Text Files (*.txt);;All Files (*)")
        );

    if (path.isEmpty())
        return;   // 使用者按取消

    if (!path.endsWith(".txt", Qt::CaseInsensitive))
        path += ".txt";

    bool ok = exportToTxt(path);
    if (ok)
        QMessageBox::information(this, "完成", "已成功匯出至：\n" + path);
    else
        QMessageBox::critical(this, "錯誤", "匯出失敗！");
}

bool MyWidget::exportToTxt(const QString &path)
{
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text))
        return false;

    QTextStream out(&f);
#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
    out.setCodec("UTF-8");
#else
    out.setEncoding(QStringConverter::Utf8);
#endif

    auto *t = ui->tableWidget;

    // 照你要的格式：每列「學號,班級,姓名,電話,」
    for (int r = 0; r < t->rowCount(); ++r) {
        QString id    = t->item(r, 0) ? t->item(r, 0)->text() : "";
        QString cls   = t->item(r, 1) ? t->item(r, 1)->text() : "";
        QString name  = t->item(r, 2) ? t->item(r, 2)->text() : "";
        QString phone = t->item(r, 3) ? t->item(r, 3)->text() : "";

        out << id    << ","
            << cls   << ","
            << name  << ","
            << phone << ",\n";
    }

    return true;
}

/* ================== 匯入（getOpenFileName） ================== */
void MyWidget::on_btnImport_clicked()
{
    ensureBaseDir();

    // ★ 作業要求：使用 QFileDialog::getOpenFileName
    QString path = QFileDialog::getOpenFileName(
        this,
        tr("匯入通訊錄"),
        baseDir,
        tr("All Supported (*.xlsx *.csv *.txt);;Excel (*.xlsx);;CSV (*.csv);;Text (*.txt);;All Files (*)")
        );

    if (path.isEmpty())
        return;   // 使用者取消

    QString suffix = QFileInfo(path).suffix().toLower();

    bool ok = false;
    if (suffix == "xlsx") {
        ok = importFromExcelXlsx(path);
    } else {
        // txt / csv 都走這裡（逗號或 Tab 皆可）
        ok = importFromCsvLike(path);
    }

    if (ok)
        QMessageBox::information(this, "完成", "匯入成功！");
    else
        QMessageBox::critical(this, "錯誤", "匯入失敗！");
}

/* ================== 匯入 CSV/TXT（通用） ================== */
bool MyWidget::importFromCsvLike(const QString &path)
{
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text))
        return false;

    QTextStream in(&f);
#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
    in.setCodec("UTF-8");
#else
    in.setEncoding(QStringConverter::Utf8);
#endif

    auto *t = ui->tableWidget;
    t->setRowCount(0);

    while (!in.atEnd()) {
        QString line = in.readLine().trimmed();
        if (line.isEmpty())
            continue;

        // 以逗號或 Tab 切割
        QStringList cols = line.split(QRegularExpression("[,\t]"),
                                      Qt::SkipEmptyParts);
        if (cols.size() < 4)
            continue;

        int row = t->rowCount();
        t->insertRow(row);
        for (int c = 0; c < 4; ++c)
            t->setItem(row, c, new QTableWidgetItem(cols[c]));
    }

    return true;
}

/* ================== 匯入 Excel xlsx（需要 Excel） ================== */
bool MyWidget::importFromExcelXlsx(const QString &path)
{
    QAxObject excel("Excel.Application");
    if (excel.isNull()) {
        QMessageBox::warning(this, "Excel 錯誤", "無法啟動 Excel，請檢查是否已安裝。");
        return false;
    }

    excel.setProperty("Visible", false);
    QAxObject *workbooks = excel.querySubObject("Workbooks");
    QAxObject *workbook =
        workbooks->querySubObject("Open(const QString&)", path);

    if (!workbook) {
        excel.dynamicCall("Quit()");
        return false;
    }

    QAxObject *sheet     = workbook->querySubObject("Worksheets(int)", 1);
    QAxObject *usedRange = sheet->querySubObject("UsedRange");
    QAxObject *rows      = usedRange->querySubObject("Rows");
    QAxObject *cols      = usedRange->querySubObject("Columns");

    int rowCount = rows->property("Count").toInt();
    int colCount = qMin(4, cols->property("Count").toInt());

    auto *t = ui->tableWidget;
    t->setRowCount(0);

    // 從第 2 列開始（第一列當標題）
    for (int r = 2; r <= rowCount; ++r) {
        t->insertRow(t->rowCount());
        for (int c = 1; c <= colCount; ++c) {
            QAxObject *cell = sheet->querySubObject("Cells(int,int)", r, c);
            QString val = cell->property("Value2").toString().trimmed();
            t->setItem(t->rowCount() - 1, c - 1, new QTableWidgetItem(val));
        }
    }

    workbook->dynamicCall("Close()");
    excel.dynamicCall("Quit()");

    return true;
}

/* ================== 結束 ================== */
void MyWidget::on_btnQuit_clicked()
{
    close();
}

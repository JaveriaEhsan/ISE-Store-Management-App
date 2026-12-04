#include "cashierwindow.h"
#include "paymentdialog.h"
#include "billdialog.h"
#include "scandialog.h"
#include "productdialog.h"
#include "heldordersdialog.h"
#include "orderlistwindow.h"
#include "models/order.h"
#include "camerawidget.h"
#include "barcode/encoder.h"     

#include <algorithm>
#include <QLineEdit>
#include <QTableWidget>
#include <QHeaderView>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QMessageBox>
#include <QEvent>
#include <QMouseEvent>
#include <QFont>
#include <QSignalBlocker>
#include <QDoubleSpinBox>
#include <QPainter>
#include <QPen>
#include <QPixmap>
#include <QIcon>
#include <QPolygonF>
#include <QTimer>
#include <QGridLayout> 
#include <QFrame>

using namespace std;

static const QString DEFAULT_CUSTOMER = "Walk In";

static QTableWidgetItem* readOnly(const QString& text, Qt::Alignment align = Qt::AlignLeft | Qt::AlignVCenter)
{
    QTableWidgetItem* item = new QTableWidgetItem(text);
    item->setFlags(item->flags() & ~Qt::ItemIsEditable);
    item->setTextAlignment(align);
    return item;
}

static QString buttonStyleBlue()
{
    return "QPushButton {"
        "  background-color: #0e106f; color: white;"
        "  font-size: 14px; font-weight: bold;"
        "  border: 2px solid #060730; border-radius: 10px;"
        "  padding: 7px 14px;"
        "}";
}

// QString primaryButtonStyle()
// {
//     return "QPushButton {"
//            "background-color: #1761D1; color: white;"
//            "font-size: 18px; font-weight: bold; border-radius: 9px;"
//            "}"
//            "QPushButton:hover { background-color: #104AA9; }"
//            "QPushButton:disabled { background-color: #A9B8D6; }";
// }

static QString buttonStyleBigBlue()
{
    return
        "QPushButton {"
        "  background-color: #1761D1; color: white;"
        "  font-size: 18px; font-weight: bold;"
        "  border: 2px solid #060730; border-radius: 10px;"
        "  padding: 12px 28px;"
        "}"
        "QPushButton:hover   { background-color: #104AA9; }"
        "QPushButton:pressed { background-color: #0e106f; }"
        "QPushButton:disabled { background-color: #A9B8D6; border-color: #8a94a3; }";
}

static QString buttonStyleGreen()
{
    return
        "QPushButton {" 
        "  background-color: #1bb336; color: white;"
        "  font-size: 18px; font-weight: bold;"
        "  border: 2px solid #0e6f20; border-radius: 10px;"
        "  padding: 12px 28px;"
        "}"
        "QPushButton:hover   { background-color: #15952C; }"
        "QPushButton:pressed { background-color: #0e6f20; }"
        "QPushButton:disabled { background-color: #A9B8D6; border-color: #8a94a3; }";
}

static QString buttonStyleRed()
{
    return
        "QPushButton {"
        "  background-color: #c0201d; color: white;"
        "  font-size: 18px; font-weight: bold;"
        "  border: 2px solid #7a1412; border-radius: 10px;"
        "  padding: 12px 28px;"
        "}"
        "QPushButton:hover   { background-color: #a01b19; }"
        "QPushButton:pressed { background-color: #7a1412; }"
        "QPushButton:disabled { background-color: #A9B8D6; border-color: #8a94a3; }";
}

// A small trash can icon, drawn with lines
static QIcon makeTrashIcon(const QColor& color, int size)
{
    const qreal dpr = 2.0;                           // sharp on high-resolution screens
    QPixmap pm(int(size * dpr), int(size * dpr));
    pm.fill(Qt::transparent);
    pm.setDevicePixelRatio(dpr);

    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(QPen(color, size / 12.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    p.setBrush(Qt::NoBrush);

    const qreal s = size;

    // lid
    p.drawLine(QPointF(s * 0.15, s * 0.25), QPointF(s * 0.85, s * 0.25));
    // handle on the lid
    p.drawLine(QPointF(s * 0.38, s * 0.25), QPointF(s * 0.38, s * 0.12));
    p.drawLine(QPointF(s * 0.38, s * 0.12), QPointF(s * 0.62, s * 0.12));
    p.drawLine(QPointF(s * 0.62, s * 0.12), QPointF(s * 0.62, s * 0.25));

    // body
    QPolygonF body;
    body << QPointF(s * 0.25, s * 0.32) << QPointF(s * 0.75, s * 0.32)
         << QPointF(s * 0.70, s * 0.88) << QPointF(s * 0.30, s * 0.88);
    p.drawPolygon(body);

    // two lines inside the body
    p.drawLine(QPointF(s * 0.42, s * 0.45), QPointF(s * 0.42, s * 0.75));
    p.drawLine(QPointF(s * 0.58, s * 0.45), QPointF(s * 0.58, s * 0.75));

    p.end();
    return QIcon(pm);
}

CashierWindow::CashierWindow(IProductRepository& products, OrderRepository& orders,
                             OrderDetailRepository& orderDetails, BillRepository& bills,
                             BillDetailRepository& billDetails, ISeasonRepository& seasons,
                             ApprovalRepository& approvals, QWidget* parent)
    : QWidget(parent), products(products), orders(orders),
      orderDetails(orderDetails), bills(bills),
      billDetails(billDetails), seasons(seasons), approvals(approvals)
{
    setWindowTitle("Superstore POS - Cashier");
    resize(1200, 660);

    // ---------- top bar ----------
    QWidget* header = new QWidget(this);
    header->setObjectName("header");
    header->setFixedHeight(100);
    header->setStyleSheet("QWidget#header { background-color: #1f3a5f; }");

    QVBoxLayout* headerLayout = new QVBoxLayout(header);
    headerLayout->setContentsMargins(28, 14, 28, 12);
    headerLayout->setSpacing(6);

    QLabel* logo = new QLabel("Superstore POS", header);
    logo->setStyleSheet("color: white; font-size: 30px; font-weight: bold;");

    QLabel* badge = new QLabel("Cashier", header);
    badge->setAlignment(Qt::AlignCenter);
    badge->setFixedSize(100, 34);
    badge->setStyleSheet(
        "background-color: #15952C; color: white; font-size: 15px;"
        "font-weight: bold; border-radius: 17px;");

    QPushButton* backButton = new QPushButton("< Back", header);
    backButton->setFixedSize(90, 34);
    backButton->setCursor(Qt::PointingHandCursor);
    backButton->setStyleSheet(
        "QPushButton { background-color: transparent; color: white;"
        "font-size: 15px; font-weight: bold; border: 2px solid white;"
        "border-radius: 17px; }"
        "QPushButton:hover { background-color: #1B3485; }");

    QHBoxLayout* brandRow = new QHBoxLayout();
    brandRow->setSpacing(12);
    brandRow->addWidget(logo);
    brandRow->addStretch(1);
    brandRow->addWidget(backButton);
    brandRow->addSpacing(10);
    brandRow->addWidget(badge);

    subtitle = new QLabel("New Order", header);
    subtitle->setStyleSheet("color: white; font-size: 17px;");

    headerLayout->addLayout(brandRow);
    headerLayout->addWidget(subtitle);

    // ---------- content below the top bar ----------
    QWidget* content = new QWidget(this);
    content->setObjectName("content");
    content->setStyleSheet("QWidget#content { background-color: #F4F6FA; }");

    const int LEFT_WIDTH = 340;  

    // ---------- customer card ----------
    nameEdit = new QLineEdit(content);
    nameEdit->setText(DEFAULT_CUSTOMER);
    nameEdit->setPlaceholderText("Walk In, or type the customer's name");
    nameEdit->selectAll();  
    nameEdit->setFixedHeight(28);

    contactEdit = new QLineEdit(content);
    contactEdit->setPlaceholderText("optional, 11 digits (03001234567)");
    contactEdit->setMaxLength(11);
    contactEdit->setFixedHeight(28);

    QFrame* customerCard = new QFrame(content);
    customerCard->setObjectName("customerCard");
    customerCard->setStyleSheet(
        "QFrame#customerCard { background: white; border: 1px solid #dde3ee; border-radius: 8px; }");
    customerCard->setFixedWidth(LEFT_WIDTH);

    QFormLayout* form = new QFormLayout(customerCard);
    form->setContentsMargins(10, 8, 10, 8);
    form->setVerticalSpacing(6);
    form->addRow("Name:", nameEdit);
    form->addRow("Contact:", contactEdit);

    // ---------- left side: live camera and typed barcode ----------
    camera = new CameraWidget(content);
    camera->setContinuous(true);              // keeps scanning, adds products automatically
    camera->setPreviewSize(LEFT_WIDTH, 255);
    camera->setFixedWidth(LEFT_WIDTH);
    camera->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Expanding);  
    camera->setStyleSheet("background: black;");

    scanStatus = new QLabel("Hold a barcode in front of the camera.", content);
    scanStatus->setWordWrap(true);
    scanStatus->setMinimumHeight(40);
    scanStatus->setFixedWidth(LEFT_WIDTH);

    barcodeEdit = new QLineEdit(content);
    barcodeEdit->setPlaceholderText("or type the 6-digit barcode");
    barcodeEdit->setMaxLength(6);
    
    QPushButton* addTypedButton = new QPushButton("Add", content);
    addTypedButton->setStyleSheet(buttonStyleBlue());
    addTypedButton->setCursor(Qt::PointingHandCursor);
    addTypedButton->setFixedWidth(70);

    QHBoxLayout* typedRow = new QHBoxLayout();
    typedRow->addWidget(barcodeEdit, 1);
    typedRow->addWidget(addTypedButton);

    QWidget* scanFooter = new QWidget(content);
    scanFooter->setFixedWidth(LEFT_WIDTH);
    QVBoxLayout* footerLayout = new QVBoxLayout(scanFooter);
    footerLayout->setContentsMargins(0, 0, 0, 0);
    footerLayout->setSpacing(6);
    footerLayout->addWidget(scanStatus);
    footerLayout->addLayout(typedRow);

    // ---------- top row of buttons (right) ----------
    QPushButton* descButton = new QPushButton("Description", content);
    editExistingButton = new QPushButton("Edit Existing Order", content);
    resumeButton = new QPushButton("Resume Held Order", content);
    descButton->setStyleSheet(buttonStyleBlue());
    editExistingButton->setStyleSheet(buttonStyleBlue());
    resumeButton->setStyleSheet(buttonStyleBlue());

    QHBoxLayout* topButtons = new QHBoxLayout();
    topButtons->setSpacing(10);
    for (QPushButton* b : { descButton, editExistingButton, resumeButton })
    {
        b->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);   // wide, but normal height
        b->setFixedHeight(38);
        topButtons->addWidget(b);
    }

    // ---------- table ----------
    // 7 columns of data + 1 column for the trash button
    table = new QTableWidget(0, 8, content);
    table->setHorizontalHeaderLabels({ "Barcode", "Product", "Quantity",
                                       "Price", "Tax", "Discount", "Total", " " });
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setAlternatingRowColors(true);
    table->setStyleSheet(
        "QTableWidget { background: white; alternate-background-color: #f4f7fc;"
        "  gridline-color: transparent; border: 1px solid #dde3ee; border-radius: 6px;"
        "  font-size: 14px; }"
        "QTableWidget::item { padding: 4px 8px; border-bottom: 1px solid #eef1f6; }"
        "QTableWidget::item:selected { background: #dbe7fb; color: #1f3a5f; }"
        "QHeaderView::section { background: #1f3a5f; color: white; font-weight: bold;"
        "  font-size: 13px; padding: 8px; border: none; }");
    table->setShowGrid(false);
    table->setFocusPolicy(Qt::NoFocus);

    QHeaderView* columnHeader = table->horizontalHeader();
    columnHeader->setSectionResizeMode(QHeaderView::ResizeToContents);
    columnHeader->setStretchLastSection(false);
    columnHeader->setSectionResizeMode(1, QHeaderView::Stretch);
    columnHeader->setSectionResizeMode(2, QHeaderView::Fixed);
    columnHeader->setSectionResizeMode(7, QHeaderView::Fixed);
    columnHeader->setMinimumSectionSize(70);
    columnHeader->setDefaultAlignment(Qt::AlignCenter);
    table->setColumnWidth(2, 110);

    table->verticalHeader()->setVisible(false);
    table->verticalHeader()->setDefaultSectionSize(36);   // space for the spin box
    table->viewport()->installEventFilter(this);

    totalsLabel = new QLabel(content);
    totalsLabel->setTextFormat(Qt::RichText);
    totalsLabel->setStyleSheet(
        "QLabel { background: white; border: 1px solid #dde3ee; border-radius: 8px;"
        "padding: 10px 14px; }");

    // ---------- bottom buttons ----------
    billButton = new QPushButton("Generate Bill", content);
    holdButton = new QPushButton("Hold Order", content);
    cancelButton = new QPushButton("Cancel Order", content);
    billButton->setStyleSheet(buttonStyleGreen());
    billButton->setMinimumHeight(52);                
    billButton->setCursor(Qt::PointingHandCursor);
    holdButton->setStyleSheet(buttonStyleBigBlue());
    cancelButton->setStyleSheet(buttonStyleRed());
    QHBoxLayout* bottom = new QHBoxLayout();
    bottom->setSpacing(12);
    bottom->addWidget(holdButton, 1);
    bottom->addWidget(cancelButton, 1);
    bottom->addWidget(billButton, 1);

    // ---------- the grid: camera and table are in the same row ----------
    QGridLayout* grid = new QGridLayout(content);
    grid->setContentsMargins(20, 16, 20, 16);
    grid->setHorizontalSpacing(8);      // 0 = touching; use 8 for a thin gap
    grid->setVerticalSpacing(10);

    grid->addWidget(customerCard, 0, 0);
    grid->addLayout(topButtons,   0, 1);
    grid->addWidget(camera,       1, 0);
    grid->addWidget(table,        1, 1);
    grid->addWidget(scanFooter,   2, 0);
    grid->addWidget(totalsLabel,  2, 1);
    grid->addLayout(bottom,       3, 0, 1, 2);    

    grid->setColumnStretch(0, 0);     
    grid->setColumnStretch(1, 1);       
    grid->setRowStretch(1, 1);      


    // ---------- whole window: header on top, content below ----------
    QVBoxLayout* root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);
    root->addWidget(header);
    root->addWidget(content, 1);

    connect(backButton, &QPushButton::clicked, this, &CashierWindow::onBack);
    connect(descButton, &QPushButton::clicked, this, &CashierWindow::onDescription);
    connect(resumeButton, &QPushButton::clicked, this, &CashierWindow::onResumeOrder);
    connect(billButton, &QPushButton::clicked, this, &CashierWindow::onGenerateBill);
    connect(holdButton, &QPushButton::clicked, this, &CashierWindow::onHoldOrder);
    connect(cancelButton, &QPushButton::clicked, this, &CashierWindow::onCancelOrder);
    connect(editExistingButton, &QPushButton::clicked, this, &CashierWindow::onEditExisting);

    // camera and typed barcode
    connect(camera, &CameraWidget::barcodeScanned, this, &CashierWindow::onBarcodeScanned);
    connect(camera, &CameraWidget::cameraError, this, [this](const QString& message) {
        setScanMessage(message + " Type the barcode below.", false);
    });
    connect(addTypedButton, &QPushButton::clicked, this, &CashierWindow::onTypedBarcode);
    connect(barcodeEdit, &QLineEdit::returnPressed, this, &CashierWindow::onTypedBarcode);

    refreshTable();

    QTimer::singleShot(0, camera, &CameraWidget::start);   // start once the window is shown
}

// Clicking an empty area of the table clears the selection
bool CashierWindow::eventFilter(QObject* watched, QEvent* event)
{
    if (watched == table->viewport() && event->type() == QEvent::MouseButtonPress)
    {
        QMouseEvent* me = static_cast<QMouseEvent*>(event);
        if (!table->indexAt(me->pos()).isValid())
        {
            table->clearSelection();
            table->setCurrentItem(nullptr);
        }
    }
    return QWidget::eventFilter(watched, event);
}

// ---------- showing the order ----------

void CashierWindow::refreshTable()
{
    {
        QSignalBlocker blocker(table);      // filling the table must not trigger onCellChanged

        const vector<BillItem>& items = service.getItems();
        table->setRowCount((int)items.size());

        QFont bold;
        bold.setBold(true);

        for (int row = 0; row < (int)items.size(); row++)
        {
            const BillItem& it = items[row];
            double lineTotal = (it.unitPrice - it.discountPerUnit + it.taxPerUnit) * it.quantity;

            const Qt::Alignment right = Qt::AlignRight | Qt::AlignVCenter;
            table->setItem(row, 0, readOnly(QString::fromStdString(it.barcode)));
            table->setItem(row, 1, readOnly(QString::fromStdString(it.name)));
            table->setItem(row, 2, readOnly(""));        
            table->setItem(row, 3, readOnly(QString::number(it.unitPrice, 'f', 2), right));
            table->setItem(row, 4, readOnly(QString::number(it.taxPerUnit, 'f', 2), right));
            table->setItem(row, 5, readOnly(QString::number(it.discountPerUnit, 'f', 2), right));
            table->setItem(row, 6, readOnly(QString::number(lineTotal, 'f', 2), right));   

            QTableWidgetItem* totalItem = readOnly(QString::number(lineTotal, 'f', 2));
            totalItem->setFont(bold);
            table->setItem(row, 6, totalItem);

            // quantity spin box
            Product p;
            bool isCount = false;
            double maxQty = 100000;
            if (products.findByBarcode(it.barcode, p))
            {
                isCount = (p.getUnit() == "count");
                maxQty = editingOrderId.empty() ? p.getQuantity() : 100000;   // the service checks edits
            }
            double minQty = isCount ? 1.0 : 0.01;

            QDoubleSpinBox* spin = new QDoubleSpinBox(table);
            spin->setDecimals(isCount ? 0 : 2);            // count: whole numbers only
            spin->setRange(minQty, std::max(maxQty, minQty));
            spin->setSingleStep(isCount ? 1.0 : 0.5);
            spin->setKeyboardTracking(false);              // typed value applies on Enter
            spin->setValue(it.quantity);

            QPushButton *trashButton = new QPushButton();
            trashButton->setIcon(makeTrashIcon(QColor("#c0392b"), 20));
            trashButton->setIconSize(QSize(20, 20));
            trashButton->setToolTip("Remove this item");
            trashButton->setCursor(Qt::PointingHandCursor);
            trashButton->setStyleSheet(
                "QPushButton { border: none; background: transparent; }"
                "QPushButton:hover { background: #fdecea; border-radius: 6px; }");

            string barcode = it.barcode;
            connect(spin, &QDoubleSpinBox::valueChanged, this,
                    [this, barcode, spin](double value) { onQuantitySpin(barcode, value, spin); });

            connect(trashButton, &QPushButton::clicked, this, [this, barcode]() 
            {
                QTimer::singleShot(0, this, [this, barcode]() { removeItemByBarcode(barcode); }); });

            table->setCellWidget(row, 2, spin);
            table->setCellWidget(row, 7, trashButton);
        }

        table->clearSelection();
        table->setCurrentItem(nullptr);
    }
    showTotals();
}

void CashierWindow::showTotals()
{
    double seasonalPercent = service.currentSeasonalPercent(seasons);
    BillTotals t = service.getTotals(seasonalPercent, 0);   // special discount is chosen in the payment dialog

    // seasonal discount line, shown only when a season is active
    QString seasonalLine;
    if (seasonalPercent > 0)
    {
        seasonalLine = QString("Seasonal discount (%1%): <b>- %2 PKR</b><br>")
            .arg(seasonalPercent, 0, 'g', 6)
            .arg(t.seasonalAmount, 0, 'f', 2);
    }

    // edit mode: old bill and what to collect or refund
    QString editInfo;
    double oldPayable = 0;
    if (!editingOrderId.empty() && service.editedBillPayable(bills, oldPayable))
    {
        double diff = t.totalPayable - oldPayable;
        editInfo = QString("<br>Old bill: %1 &nbsp;&nbsp; %2")
            .arg(oldPayable, 0, 'f', 2)
            .arg(diff >= 0 ? QString("<b>Collect: %1</b>").arg(diff, 0, 'f', 2)
                           : QString("<b>Refund: %1</b>").arg(-diff, 0, 'f', 2));
    }

    totalsLabel->setText(
        QString("Without tax: %1 &nbsp;&nbsp; Discount: %2 &nbsp;&nbsp; Tax: %3<br>"
                "%4"
                "<span style='font-size:22px; font-weight:bold; color:#1f3a5f;'>"
                "PAYABLE: %5 PKR</span>%6")
            .arg(t.totalWithoutTax, 0, 'f', 2)
            .arg(t.totalDiscount, 0, 'f', 2)
            .arg(t.totalTax, 0, 'f', 2)
            .arg(seasonalLine)
            .arg(t.totalPayable, 0, 'f', 2)
            .arg(editInfo));
    totalsLabel->setStyleSheet(
    "QLabel { background: white; border: 1px solid #dde3ee; border-radius: 8px;"
    "padding: 10px 14px; }");
}

void CashierWindow::resetScreen()
{
    service.clear();
    editingOrderId.clear();
    setEditMode(false);
    nameEdit->clear();
    contactEdit->clear();
    refreshTable();
}

void CashierWindow::showNotFound(const string& barcode)
{
    QMessageBox::warning(this, "Product not found",
        "No product exists against the barcode " + QString::fromStdString(barcode) +
        ".\n\nCheck the barcode and try again.");
}

// A name may contain only letters and spaces, and at least one letter
bool CashierWindow::isValidName(const QString& name) const
{
    for (QChar c : name)
    {
        if (!c.isLetter() && !c.isSpace() && c!="." && c!="'") return false;
    }
    return true;
}

// Contact is optional. If given, it must be exactly 11 digits (for example 03001234567)
bool CashierWindow::isValidContact(const QString& customerContact) const
{
    if (customerContact.isEmpty()) return true;       // optional
    if (customerContact.size() != 11) return false;
    for (QChar c : customerContact)
    {
        if (!c.isDigit()) return false;
    }
    return true;
}

bool CashierWindow::readCustomer(string& name, string& contact)
{
    QString nameText = nameEdit->text().trimmed();
    if (nameText.isEmpty())
    {
        nameText = DEFAULT_CUSTOMER;         
        nameEdit->setText(nameText);
    }
    if (!isValidName(nameText))
    {
        QMessageBox::warning(this, "Invalid name",
            "The customer name can contain only letters and spaces.\n"
            "Numbers and symbols are not allowed.");
        nameEdit->setFocus();
        return false;
    }

    QString contactText = contactEdit->text().trimmed();
    if (!isValidContact(contactText))
    {
        QMessageBox::warning(this, "Invalid contact",
            "The contact number must be exactly 11 digits, for example 03001234567.\n"
            "Leave it empty if the customer has no number.");
        contactEdit->setFocus();
        return false;
    }

    name = nameText.toStdString();
    contact = contactText.toStdString();
    return true;
}

// ---------- buttons ----------

void CashierWindow::onBack()
{
    if (!service.getItems().empty())
    {
        if (QMessageBox::question(this, "Go back",
                "This order has items. Going back will discard it. Continue?")
            != QMessageBox::Yes)
        {
            return;
        }
    }
    resetScreen();
    close();  // the main window reappears
}

void CashierWindow::setScanMessage(const QString& text, bool good)
{
    scanStatus->setText(text);
    scanStatus->setStyleSheet(good ? "color: #15952C; font-weight: bold;"
                                   : "color: #C62828; font-weight: bold;");
}

void CashierWindow::onBarcodeScanned(const QString& barcode)
{
    addByBarcode(barcode.toStdString());
}

void CashierWindow::onTypedBarcode()
{
    string text = barcodeEdit->text().trimmed().toStdString();
    barcodeEdit->selectAll();    
    barcodeEdit->setFocus();
    if (!isvalidInput(text))
    {
        setScanMessage("Enter exactly 6 digits. The first digit cannot be 0.", false);
        return;
    }
    addByBarcode(text);
}

void CashierWindow::addByBarcode(const string& barcode)
{
    if (!isActiveWindow()) return;
    if (busy) return;
    busy = true;

    products.load();

    Product p;
    string error;
    if (!products.findByBarcode(barcode, p))
    {
        setScanMessage("No product exists against barcode " +
                       QString::fromStdString(barcode) + ".", false);
    }
    else if (!service.addItem(p, 1, error))
    {
        setScanMessage(QString::fromStdString(error), false);
    }
    else
    {
        refreshTable();
        setScanMessage("Added: " + QString::fromStdString(p.getName()), true);

        // select the row so the quantity can be changed right away
        const vector<BillItem>& items = service.getItems();
        for (size_t i = 0; i < items.size(); i++)
        {
            if (items[i].barcode == barcode)
            {
                table->selectRow((int)i);
                table->scrollToItem(table->item((int)i, 0));
                break;
            }
        }
    }

    busy = false;
}

void CashierWindow::onDescription()
{
    const vector<BillItem>& items = service.getItems();

    string barcode;
    if (!table->selectedItems().isEmpty())
    {
        int row = table->currentRow();
        if (row < 0 || row >= (int)items.size()) return;
        barcode = items[row].barcode;
    }
    else if (!askBarcode(barcode))
    {
        return;
    }

    Product p;
    if (!products.findByBarcode(barcode, p))
    {
        showNotFound(barcode);
        return;
    }
    showProduct(p);
}

void CashierWindow::onQuantitySpin(const string& barcode, double value, QDoubleSpinBox* spin)
{
    const vector<BillItem>& items = service.getItems();
    int row = -1;
    for (int i = 0; i < (int)items.size(); i++)
    {
        if (items[i].barcode == barcode) { row = i; break; }
    }
    if (row < 0) return;

    double oldQuantity = items[row].quantity;

    Product p;
    string error;
    if (!products.findByBarcode(barcode, p))
        error = "This product is no longer in the inventory.";
    else
        service.setQuantity(p, value, error);

    if (!error.empty())
    {
        QMessageBox::warning(this, "Quantity", QString::fromStdString(error));
        QSignalBlocker blocker(spin);
        spin->setValue(oldQuantity);                
        return;
    }

    // accepted: update this row's total and the order totals
    const BillItem& it = service.getItems()[row];
    double lineTotal = (it.unitPrice - it.discountPerUnit + it.taxPerUnit) * it.quantity;
    if (table->item(row, 6))
        table->item(row, 6)->setText(QString::number(lineTotal, 'f', 2));
    table->selectRow(row);                         
    showTotals();
}

void CashierWindow::onGenerateBill()
{
    if (service.getItems().empty())
    {
        QMessageBox::warning(this, "Generate bill", "The order is empty.");
        return;
    }

    string name, contact;
    if (!readCustomer(name, contact)) return;

    double seasonal = service.currentSeasonalPercent(seasons);
    PaymentDialog paymentDialog(name, contact, service.getItems(), seasonal, this);

    if (!editingOrderId.empty())
    {
        double oldPayable = 0;
        if (!service.editedBillPayable(bills, oldPayable))
        {
            QMessageBox::critical(this, "Edit order",
                "The old bill of this order was not found. The edit cannot be saved.");
            return;
        }
        paymentDialog.setEditMode(oldPayable);
    }

    if (paymentDialog.exec() != QDialog::Accepted) return;
    CheckoutInfo info = paymentDialog.info();     // the dialog already set the seasonal percent

    CheckoutResult result;
    string error;
    bool ok = service.checkout(info, products, orders, orderDetails,
                               bills, billDetails, result, error, &approvals);
    bool saved = !result.bill.billId.empty();

    if (!ok && !saved)          // nothing was saved: stay on this screen
    {
        QMessageBox::critical(this, "Could not generate the bill", QString::fromStdString(error));
        refreshTable();
        return;
    }
    if (!ok && saved)           // saved, but stock, old bill or approval update failed
    {
        QMessageBox::warning(this, "Warning", QString::fromStdString(error));
    }
    BillDialog billDialog(result, this, &products);
    billDialog.exec();
    resetScreen();
}

// Saves the current order as "on-hold" and starts a new, empty order
void CashierWindow::onHoldOrder()
{
    if (service.getItems().empty())
    {
        QMessageBox::warning(this, "Hold order", "The order is empty.");
        return;
    }

    string name, contact;
    if (!readCustomer(name, contact)) return;

    string orderId, error;
    if (!service.holdOrder(name, contact, orders, orderDetails, orderId, error))
    {
        QMessageBox::critical(this, "Could not hold the order", QString::fromStdString(error));
        return;
    }

    QMessageBox::information(this, "Order on hold",
        "The order was put on hold.\nOrder ID: " + QString::fromStdString(orderId) +
        "\n\nUse \"Resume Held Order\" to continue it later.");
    resetScreen();
}

// Lists the held orders and loads the chosen one back into the screen
void CashierWindow::onResumeOrder()
{
    if (!service.getItems().empty())
    {
        QMessageBox::warning(this, "Resume order",
            "Finish, hold or cancel the current order first.");
        return;
    }

    vector<Order> held = orders.findByStatus(STATUS_ON_HOLD);
    if (held.empty())
    {
        QMessageBox::information(this, "Resume order", "There are no held orders.");
        return;
    }

    HeldOrdersDialog dialog(held, this);
    if (dialog.exec() != QDialog::Accepted) return;
    Order chosen = dialog.selectedOrder();

    string error;
    bool loaded = service.resumeOrder(chosen.orderId, products, orderDetails, error);
    if (!loaded)
    {
        QMessageBox::warning(this, "Resume order",
            "The order could not be loaded.\n" + QString::fromStdString(error));
        return;
    }
    if (!error.empty())     // some items could not be restored (for example out of stock)
    {
        QMessageBox::warning(this, "Resume order",
            "Some items could not be restored:\n" + QString::fromStdString(error));
    }

    QString name = QString::fromStdString(chosen.customerName);
    name.replace('_', ' ');                       // the file stores spaces as _
    nameEdit->setText(name);
    contactEdit->setText(chosen.customerContact == "-" ? QString() : QString::fromStdString(chosen.customerContact));
    refreshTable();
}

void CashierWindow::onCancelOrder()
{
    if (service.getItems().empty())
    {
        QMessageBox::warning(this, "Cancel order", "The order is empty.");
        return;
    }

    if (!editingOrderId.empty())
    {
        if (QMessageBox::question(this, "Cancel edit",
                "Discard the changes to order " + QString::fromStdString(editingOrderId) +
                "?\nThe order and its bill stay as they were.") == QMessageBox::Yes)
            resetScreen();
        return;
    }

    if (service.getItems().empty()) { resetScreen(); return; }
    if (QMessageBox::question(this, "Cancel order", "Remove all items from this order?")
        == QMessageBox::Yes)
        resetScreen();
}

void CashierWindow::onEditExisting()
{
    if (!service.getItems().empty())
    {
        QMessageBox::warning(this, "Edit order",
            "Finish, hold or cancel the current order first.");
        return;
    }

    OrderListWindow dialog(orders, approvals, this);
    if (dialog.exec() != QDialog::Accepted) return;

    startEdit(dialog.selectedOrderId());     // shows its own message if loading fails
}

void CashierWindow::setEditMode(bool on)
{
    billButton->setText(on ? "Save Changes" : "Generate Bill");
    cancelButton->setText(on ? "Cancel Edit" : "Cancel Order");
    holdButton->setEnabled(!on);          // a paid order cannot be put on hold
    resumeButton->setEnabled(!on);
    editExistingButton->setEnabled(!on);
    nameEdit->setReadOnly(on);            // only the items can be edited
    contactEdit->setReadOnly(on);
    subtitle->setText(on ? "Editing paid order " + QString::fromStdString(editingOrderId)
                         : QString("New Order"));
}

bool CashierWindow::startEdit(const string& orderId)
{
    if (!service.getItems().empty())
    {
        QMessageBox::warning(this, "Edit order", "Finish, hold or cancel the current order first.");
        return false;
    }

    Order order;
    if (!orders.findById(orderId, order))
    {
        QMessageBox::warning(this, "Edit order", "Order not found.");
        return false;
    }

    string error;
    // for a paid order the service checks the manager's approval itself
    if (!service.loadOrderForEdit(orderId, products, orders, orderDetails, approvals, error))
    {
        QMessageBox::warning(this, "Edit order", QString::fromStdString(error));
        return false;
    }
    if (!error.empty())     // a held order can load with a warning
    {
        QMessageBox::warning(this, "Edit order",
            "Some items could not be restored:\n" + QString::fromStdString(error));
    }

    editingOrderId = (order.status == STATUS_PAID) ? orderId : "";

    QString name = QString::fromStdString(order.customerName);
    name.replace('_', ' ');
    nameEdit->setText(name);
    contactEdit->setText(order.customerContact == "-" ? QString()
                                                      : QString::fromStdString(order.customerContact));
    setEditMode(!editingOrderId.empty());
    refreshTable();
    return true;
}

void CashierWindow::removeItemByBarcode(const std::string& barcode)
{
    service.removeItem(barcode);
    refreshTable();                             // rebuilds the rows and updates the totals
}

// ---------- dialogs ----------

bool CashierWindow::askBarcode(string& barcode)
{
    camera->stop();                          // the dialog needs the camera
    ScanDialog dialog(this);
    bool ok = (dialog.exec() == QDialog::Accepted);
    if (ok) barcode = dialog.barcode().toStdString();
    camera->start();                         // back to continuous scanning
    return ok;
}

void CashierWindow::showProduct(const Product& p)
{
    ProductDialog dialog(p, this); 
    dialog.exec();
}
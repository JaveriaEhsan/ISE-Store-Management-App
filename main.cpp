#include <QApplication>
#include <QMessageBox>
#include <QDir>
#include <string>
#include "config.h"
#include "data/ProductRepository.h"
#include "data/OrderRepository.h"
#include "data/OrderDetailRepository.h"
#include "data/BillRepository.h"
#include "data/BillDetailRepository.h"
#include "data/ApprovalRepository.h"
#include "data/SeasonRepository.h"
#include "data/CategoryRepository.h"
#include "gui/mainwindow.h"
using namespace std;
#include <QCoreApplication>
#include <QDir>
#include <QFile>

// Goes up from the exe folder until it finds Product.txt, and works from that folder.
// This way the program finds its data files even when Visual Studio starts it from out/build.
static void useProjectFolder()
{
    QDir dir(QCoreApplication::applicationDirPath());
    for (int i = 0; i < 6; i++)
    {
        if (QFile::exists(dir.filePath("Product.txt")))
        {
            QDir::setCurrent(dir.absolutePath());
            return;
        }
        if (!dir.cdUp())
        {
            return;
        }
    }
}
int main(int argc, char* argv[])
{

    QApplication app(argc, argv);
    useProjectFolder();
    // 1. load the products 
    ProductRepository products(PRODUCT_FILE);
    if (!products.load())
    {
        QMessageBox::critical(nullptr, "Product file not found",
            QString("Could not find ") + QString::fromStdString(PRODUCT_FILE) +
            "\n\nThe program was started from:\n" + QDir::currentPath() +
            "\n\nStart it from the project folder.");
        return 1;
    }

    CategoryRepository categories(CATEGORY_FILE);
    // if (!categories.load())
    // {
    //     QMessageBox::critical(nullptr, "Category file not found",
    //         QString("Could not find ") + QString::fromStdString(CATEGORY_FILE) +
    //         "\n\nThe program was started from:\n" + QDir::currentPath() +
    //         "\n\nStart it from the project folder.");
    //     return 1;
    // }

    // 2. tell the user about product lines that were skipped
    if (products.getSkippedCount() > 0)
    {
        QString message;
        for (const string& e : products.getErrors())
        {
            message += QString::fromStdString(e) + "\n";
        }
        QMessageBox::warning(nullptr, "Some product lines were skipped", message);
    }

    // 3. the other repositories (they use their own file names for now)
    OrderRepository orders;
    OrderDetailRepository orderDetails;
    BillRepository bills;
    BillDetailRepository billDetails;
    SeasonRepository seasons;
    ApprovalRepository approvals;
    seasons.load();

    // 4. give them all to the main window
    MainWindow window(products, categories, orders, orderDetails, bills, billDetails, seasons, approvals);
    window.show();
    return app.exec();
}
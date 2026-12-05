# Superstore App - 3rd Semester ISE Project at FAST

A standalone C++ desktop application for a small store to manage inventory
and record sales with minimal typing. Cashiers scan barcodes with a camera
to build orders and generate bills. Managers manage products, seasons, approvals and reports.

## Group Members
- Ayesha Javed - [role, e.g. Product model, ProductRepository, product and inventory screens]
- Ammara Ishtiaq - [role, e.g. Order, Bill and Approval repositories, manager screens]
- Rimsha Mushtaq - [role, e.g. BarcodeScanner, CameraWidget, Bill PDF, Reports]
- Meerab Babar - [role, e.g. BillCalculator, OrderService, payment and bill dialogs]
- Javeria Ehsan - Qt setup, CMake, main window, cashier window, integration, GitHub, testing and README

## Increments

### Increment 1: Barcode Generator and Reader
- Generate a barcode from a 6-digit number, show it and save it as an image.
- Read a barcode image and show the 6-digit number.
- The barcode table, encoder and decoder are written by us. OpenCV is used only for images.

### Increment 2: Point of Sale GUI
- The whole system is a GUI (Qt 6 Widgets). Barcode reading is camera based, with a typed box as backup.
- The cashier records an order, generates a bill, and the order and bill are saved to text files.
- Cashier can hold/resume an order.
- The manager views barcodes, inventory, adds products and updates price and stock.

### Increment 3: Discounts, Editing Orders, Approvals and Reports
- Seasonal and special discounts on bills.
- Editing of paid orders with manager approval.
- Revised bills, bill PDF and manager reports.

## Features

**Main window**
- Cashier and Manager buttons, live date and time, number of products and low stock count.
- Small badges: "pending" on Manager (requests waiting) and "approved" on Cashier (orders ready to edit).

**Cashier**
- Add Product to Bill: scan with the camera (or type the barcode). The product is added with quantity 1.
- Change the quantity in the table. Count products accept whole numbers, weight products accept up to 2 decimals. A quantity above the stock is rejected.
- Description: shows the details of the selected product (or asks for a barcode if no row is selected).
- Remove Item, Cancel Order and Back.
- Customer name defaults to "Walk In" and can be changed. Contact is optional (11 digits).
- Hold Order and Resume Held Order.
- Generate Bill: choose payment mode (cash, card, wallet), merchant (for card and wallet) and special discount (0 to 8 percent). The order, order details and bill are saved, stock is reduced and shows the bill on screen (can be downloaded as PDF).
- Edit Existing Order: see the next section.

**Editing a paid order**
- The cashier opens Edit Existing Order. It lists paid orders from the last 7 days.
- The cashier clicks Request Approval. The request is saved as pending.
- The manager opens Approval Requests, sees the items of the order, and approves or rejects.
- After approval, the cashier clicks Edit, changes the items and clicks Save Changes.
- One approval allows one edit. After saving, the request becomes used.

Held orders are edited through Resume and need no approval.

**Bills after an edit**
- The old bill is kept and marked edited. A new bill with a new bill id is created for the same order id.
- The new bill and PDF show "REVISED - replaces bill X". The old bill shows "EDITED - replaced by bill Y".
- Only the difference is paid: the cashier collects extra money if the new total is higher, or refunds if it is lower. The new bill stores the full figures.
- Stock changes only by the difference in quantities.
- If saving fails half way, the new bill is marked cancelled and the old records are restored.

**Manager**
- View Barcode, Inventory, Add New Product, Update Price / Quantity and Product Scan.
- Seasons: add and manage seasonal discounts (name, dates, percent, active).
- Approval Requests: approve or reject edit requests
- Reports in table form: incomplete orders, completed orders, cash sales (daily, weekly, monthly, yearly or a chosen period), all sales with discounts, top ten most sold items, and top ten items with the most stock.
- Bill PDF export.

## Discount Rules
- Product discount and tax are per unit, in PKR.
- Seasonal discount: the highest active season whose dates include today. It is a percent of (total without tax - product discounts).
- Special discount: chosen by the cashier, 0 to 8 percent, taken from the same amount.
- Payable = total without tax - product discounts - seasonal - special + tax.

## How the Barcode Works
- Each digit has a 7-bit pattern (1 = black bar, 0 = white bar).
- Barcode = start marker (101) + 6 digit patterns + end marker (101).
- Total length: 3 + (6 x 7) + 3 = 48 bits.
- For camera frames, the scanner finds the barcode region, reads several rows and decodes a noisy row. A number is accepted after it is read 3 times in a row.

## Data Files
All files are in the project folder. Fields are separated by a single space, every line ends with `#`, spaces inside names are written as `_`, and empty values are written as `-`. Dates are written as yyyy-MM-dd.

| File | Content |
|------|---------|
| `Product.txt` | id, category id, barcode, acronym (max 8), name, unit (count/weight), unit price, tax, discount, available quantity, barcode image path |
| `PCategory.txt` | category id, name, acronym |
| `Seasons.txt` | start date, end date, discount percent, status |
| `Order.txt` | order id (8 digits, last two = day), date, time, customer name, contact (`-` if none), status, payment amount, payment mode, merchant |
| `OrderDetail.txt` | order id, product id, product barcode, quantity (one line per product) |
| `Bill.txt` | bill id, customer name, order id, total without tax, tax, product discount, payable, amount received, balance returned, status(paid, edited or cancelled), seasonal discount, special discount, date, time |
| `BillDetail.txt` | bill id, acronym, unit price, quantity, discount (one line per product) |
| `Approvals.txt` | request id, order id, request date and time, status (pending, approved, rejected, used), decision date and time |

- In `Bill.txt`, one line is one bill. 
- Tax and discount are per unit, in PKR.
- Payable = total without tax - total discount + total tax.
- `Order.txt`, `Approvals.txt`, `Seasons.txt`, `OrderDetail.txt` and `Bill.txt` are created by the program. `barcodes/` holds one image per product (`barcodes/<barcode>.png`).
- Order ids, bill ids and request ids are unique.

## Design (SRP and OCP)

| Folder | Role |
|--------|------|
| `barcode/` | Encoder, decoder, drawer and reader from Increment 1 |
| `camera/` | `BarcodeScanner` and `noisycameradecoder`: pixels to number |
| `models/` | Plain data: `Product`, `Order`, `OrderDetail`, `Bill`, `Approval` |
| `data/` | Repositories that read and write the text files, `IdGenerator`, `TextFormat` |
| `services/` | Rules: `BillCalculator` (totals), `DiscountRules`, `OrderService` (cart, stock checks, hold, resume, checkout), `ReportService`, `DateUtil` |
| `gui/` | Windows and dialogs |

- `IProductRepository` is an interface, so the storage can change without touching the services or windows.
- Rules live in services. Windows only show data and call the services.
- A new discount type is a new class, and BillCalculator does not change.
- All windows share one set of repository objects created in main.cpp.

## Assumptions
- The 7 days for editing are counted from the order date, which equals the payment date because orders are paid at billing. The check is made again when the edit is saved.
- An edited order is priced again at current product prices and the current seasonal discount, as in a real return or exchange.
- An edited order keeps its original date, so an edit does not extend the 7 days.
- Cash sales and reports use the order date and the latest order amount. Edited (replaced) bills are not counted in sales totals.
- "Completed" orders mean paid or archived. "Incomplete" means not paid and not archived.
- Weekly reports mean the last 7 days including today. Monthly and yearly reports start from the 1st.
- On an edit, the payment mode and special discount are entered again by the cashier.
- Old bills read from file show the current product name, or the acronym if the product was deleted. 

## Requirements
- C++17 compiler
- Qt 6.5 or newer (Widgets, PDF support)
- OpenCV 4.12.0 (other 4.x versions should also work)
- CMake 3.16 or newer
- A webcam (for camera scanning)
- Windows: Visual Studio 2022 (or Build Tools) with "Desktop development with C++"

## Build and Run

### Windows
1. Install Qt 6 (MSVC 2022 64-bit kit) and extract OpenCV to `C:\opencv`.
2. Add `C:\opencv\build\x64\vc16\bin` to your PATH and restart the terminal or editor.
3. In the project folder (use your own Qt version in the path):
```
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -DOpenCV_DIR=C:/opencv/build/x64/vc16/lib -DCMAKE_PREFIX_PATH=C:/Qt/6.12.0/msvc2022_64
cmake --build build --config Release
build\Release\store_app.exe
```
4. If a Qt DLL is missing when running, execute `windeployqt build\Release\store_app.exe`.

### macOS
```
xcode-select --install
brew install cmake opencv qt
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/store_app
```

**Always run the program from the project folder**, so `Product.txt`, the other data files and `barcodes/` are found.

## Project Structure
```
.
|-- main.cpp              # starts the app, loads products, wires repositories
|-- config.h              # data file names and settings (for example the 7-day edit limit)
|-- shared.h              # barcode constants
|-- Product.txt           # sample products
|-- Category.txt          # product categories
|-- Seasons.txt           # seasonal discounts
|-- Order.txt             # orders (created by the program)
|-- OrderDetail.txt       # order lines (created by the program)
|-- Bill.txt              # bills (created by the program)
|-- BillDetail.txt        # bill lines (created by the program)
|-- Approvals.txt         # edit requests (created by the program)
|-- barcodes/             # barcode images of the products
|-- barcode/              # encoder, decoder, drawer, reader
|-- camera/               # barcodescanner, noisycameradecoder
|-- models/               # product, category, season, order, orderDetail, bill, approval
|-- data/                 # repositories (product, category, season, order, orderDetail,
|                         # bill, billDetail, approval), IdGenerator, TextFormat
|-- services/             # BillCalculator, DiscountRules, OrderService, ReportService, DateUtil
|-- gui/                  # mainwindow, cashierwindow, orderlistwindow, managerwindow,
|                         # managerapprovaldialog, seasonwindow, reportswindow,
|                         # inventorywindow, scandialog, camerawidget, productdialog,
|                         # addproductdialog, paymentdialog, billdialog, heldordersdialog,
|                         # BillPdfExporter
|-- CMakeLists.txt
|-- .gitignore
|-- README.md
```

## Testing
| Action | Expected result |
|--------|-----------------|
| Scan a valid product barcode | Product added with quantity 1 |
| Barcode not in `Product.txt` | "No product exists against the barcode ..." |
| Typed barcode `012345`, `12345`, `abc` | Rejected in the scan dialog |
| Quantity above stock | Rejected with a message, old value restored |
| Count product, decimal quantity | Not accepted |
| Weight product, `0.5` | Accepted |
| Customer name `Ali123` | "Invalid name" |
| Contact with 10 digits or letters | "Invalid contact" |
| Generate bill with empty order | Blocked with a message |
| Generate bill (paid) | Three files updated, stock reduced, bill shown |
| Hold order, then Resume | Items, name and contact come back, no stock change while held |
| Resume then Generate Bill | Held record replaced by the paid order |
| Manager: View Barcode `999999` | "Product does not exist" |
| Manager: Add New Product | Line added to `Product.txt`, image created |
| Camera busy or unplugged | Message shown, typed barcode still works |

## Known Limitations
- Camera scanning needs good light and a flat, straight barcode on a plain background. Tilt, glare and blur are not handled.
- Camera access uses the first camera.
- Do not edit the data files while the program is running.
- Files are rewritten as a whole on update, which is fine for a small store but not for many users at once.
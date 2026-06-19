#pragma once

#using <System.dll>
#using <System.Windows.Forms.dll>
#using <System.Drawing.dll>
#using <System.Data.dll>

#include "InventoryEngine.h"
#include "HistoryForm.h"

using namespace System;
using namespace System::Windows::Forms;
using namespace System::Drawing;
using namespace System::Collections::Generic;

namespace ProdTrack {

    public delegate void UpdateGridDelegate();

    public ref class InputDialog : public Form
    {
    private:
        TextBox^ txtInput;
        Button^ btnOk;
        Button^ btnCancel;
    public:
        String^ Result;

        InputDialog(String^ prompt, String^ title, String^ defaultValue)
        {
            this->Text = title;
            this->FormBorderStyle = System::Windows::Forms::FormBorderStyle::FixedDialog;
            this->StartPosition = FormStartPosition::CenterParent;
            this->Size = Drawing::Size(400, 150);
            this->MaximizeBox = false;
            this->MinimizeBox = false;

            Label^ lblPrompt = gcnew Label();
            lblPrompt->Text = prompt;
            lblPrompt->Location = Drawing::Point(12, 15);
            lblPrompt->Size = Drawing::Size(360, 25);

            txtInput = gcnew TextBox();
            txtInput->Text = defaultValue;
            txtInput->Location = Drawing::Point(12, 45);
            txtInput->Size = Drawing::Size(360, 23);

            btnOk = gcnew Button();
            btnOk->Text = L"OK";
            btnOk->Location = Drawing::Point(180, 80);
            btnOk->Size = Drawing::Size(75, 25);
            btnOk->Click += gcnew EventHandler(this, &InputDialog::OnOk);

            btnCancel = gcnew Button();
            btnCancel->Text = L"Отмена";
            btnCancel->Location = Drawing::Point(270, 80);
            btnCancel->Size = Drawing::Size(75, 25);
            btnCancel->Click += gcnew EventHandler(this, &InputDialog::OnCancel);

            this->Controls->Add(lblPrompt);
            this->Controls->Add(txtInput);
            this->Controls->Add(btnOk);
            this->Controls->Add(btnCancel);
        }

        void OnOk(Object^ sender, EventArgs^ e)
        {
            Result = txtInput->Text;
            this->DialogResult = System::Windows::Forms::DialogResult::OK;
            this->Close();
        }

        void OnCancel(Object^ sender, EventArgs^ e)
        {
            Result = nullptr;
            this->DialogResult = System::Windows::Forms::DialogResult::Cancel;
            this->Close();
        }
    };

    public ref class MainForm : public Form
    {
    private:
        InventoryEngine^ engine;
        DataGridView^ dataGrid;
        TextBox^ txtQty;
        TextBox^ txtPrice;
        Button^ btnQtyMinus;
        Button^ btnQtyPlus;
        Button^ btnPriceMinus;
        Button^ btnPricePlus;
        Button^ btnIncome;
        Button^ btnOutcome;
        Button^ btnHistory;
        Button^ btnAddCategory;
        Button^ btnDeleteCategory;
        Label^ lblResult;
        Label^ lblSelectedItem;
        String^ selectedItem;

        void SafeRefreshGrid()
        {
            if (this->InvokeRequired)
            {
                this->Invoke(gcnew UpdateGridDelegate(this, &MainForm::SafeRefreshGrid));
                return;
            }
            RefreshGrid();
        }

        void RefreshGrid()
        {
            dataGrid->Rows->Clear();
            dataGrid->Columns->Clear();
            dataGrid->Columns->Add(L"Name", L"Наименование");
            dataGrid->Columns->Add(L"Stock", L"Остаток");
            dataGrid->Columns->Add(L"AvgCost", L"Ср. себест., руб.");
            dataGrid->Columns[0]->Width = 200;
            dataGrid->Columns[1]->Width = 100;
            dataGrid->Columns[2]->Width = 120;

            List<String^>^ names = engine->GetAllItemNames();
            if (names->Count == 0)
            {
                dataGrid->Rows->Add(L"(нет данных)", L"0.00", L"0.00");
                selectedItem = nullptr;
                lblSelectedItem->Text = L"Выбранный товар: —";
                return;
            }

            for each (String ^ name in names)
            {
                double stock, avgCost;
                engine->GetStockInfo(name, stock, avgCost);
                dataGrid->Rows->Add(name, stock.ToString("0.00"), avgCost.ToString("0.00"));
            }
        }

        void UpdateSelectedItem()
        {
            if (dataGrid->SelectedRows->Count > 0)
            {
                DataGridViewRow^ row = dataGrid->SelectedRows[0];
                if (row->Cells[0]->Value != nullptr)
                {
                    selectedItem = row->Cells[0]->Value->ToString();
                    lblSelectedItem->Text = L"Выбранный товар: " + selectedItem;
                    return;
                }
            }
            selectedItem = nullptr;
            lblSelectedItem->Text = L"Выбранный товар: —";
        }

        void AddNewCategory()
        {
            InputDialog^ dialog = gcnew InputDialog(L"Введите название новой категории:", L"Добавление категории", L"");
            if (dialog->ShowDialog(this) == System::Windows::Forms::DialogResult::OK)
            {
                String^ newName = dialog->Result;
                if (String::IsNullOrWhiteSpace(newName))
                    return;

                if (engine->AddCategory(newName))
                {
                    RefreshGrid();
                    lblResult->Text = L"✓ Категория \"" + newName + L"\" создана.";
                    for (int i = 0; i < dataGrid->Rows->Count; i++)
                    {
                        if (dataGrid->Rows[i]->Cells[0]->Value->ToString() == newName)
                        {
                            dataGrid->ClearSelection();
                            dataGrid->Rows[i]->Selected = true;
                            break;
                        }
                    }
                }
                else
                {
                    lblResult->Text = L"Ошибка: категория с таким именем уже существует!";
                }
            }
        }

        void DeleteSelectedCategory()
        {
            if (String::IsNullOrEmpty(selectedItem))
            {
                lblResult->Text = L"Сначала выберите категорию для удаления!";
                return;
            }

            System::Windows::Forms::DialogResult res = MessageBox::Show(
                L"Вы действительно хотите удалить категорию \"" + selectedItem + L"\"?\nВсе данные по этой категории будут безвозвратно удалены.",
                L"Подтверждение удаления",
                MessageBoxButtons::YesNo,
                MessageBoxIcon::Warning);

            if (res == System::Windows::Forms::DialogResult::Yes)
            {
                if (engine->DeleteCategory(selectedItem))
                {
                    RefreshGrid();
                    lblResult->Text = L"✓ Категория \"" + selectedItem + L"\" удалена.";
                    selectedItem = nullptr;
                }
                else
                {
                    lblResult->Text = L"Ошибка при удалении категории.";
                }
            }
        }

        void AdjustQuantity(double delta)
        {
            double val;
            if (Double::TryParse(txtQty->Text, val))
            {
                val += delta;
                if (val < 0) val = 0;
                txtQty->Text = val.ToString("0.00");
                txtQty->ForeColor = Drawing::Color::Black;
            }
        }

        void AdjustPrice(double delta)
        {
            double val;
            if (Double::TryParse(txtPrice->Text, val))
            {
                val += delta;
                if (val < 0) val = 0;
                txtPrice->Text = val.ToString("0.00");
                txtPrice->ForeColor = Drawing::Color::Black;
            }
        }

    public:
        MainForm(void)
        {
            InitializeComponent();
            engine = gcnew InventoryEngine(Application::StartupPath + "\\data");
            RefreshGrid();
        }

    private:
        void InitializeComponent(void)
        {
            this->Text = L"Счетовод - Система учёта";
            this->Size = Drawing::Size(850, 550);
            this->StartPosition = FormStartPosition::CenterScreen;
            this->FormBorderStyle = System::Windows::Forms::FormBorderStyle::FixedSingle;
            this->MaximizeBox = false;

            this->dataGrid = gcnew DataGridView();
            this->dataGrid->Location = Drawing::Point(12, 12);
            this->dataGrid->Size = Drawing::Size(810, 300);
            this->dataGrid->AllowUserToAddRows = false;
            this->dataGrid->ReadOnly = true;
            this->dataGrid->AutoSizeColumnsMode = DataGridViewAutoSizeColumnsMode::None;
            this->dataGrid->BackgroundColor = Drawing::Color::White;
            this->dataGrid->BorderStyle = System::Windows::Forms::BorderStyle::Fixed3D;
            this->dataGrid->SelectionMode = DataGridViewSelectionMode::FullRowSelect;
            this->dataGrid->MultiSelect = false;
            this->dataGrid->SelectionChanged += gcnew EventHandler(this, &MainForm::OnSelectionChanged);

            this->lblSelectedItem = gcnew Label();
            this->lblSelectedItem->Location = Drawing::Point(12, 325);
            this->lblSelectedItem->Size = Drawing::Size(300, 25);
            this->lblSelectedItem->Text = L"Выбранный товар: —";
            this->lblSelectedItem->Font = gcnew Drawing::Font(L"Segoe UI", 9, FontStyle::Bold);

            Label^ lblQty = gcnew Label();
            lblQty->Text = L"Количество:";
            lblQty->Location = Drawing::Point(12, 360);
            lblQty->Size = Drawing::Size(70, 23);

            this->txtQty = gcnew TextBox();
            this->txtQty->Location = Drawing::Point(85, 358);
            this->txtQty->Size = Drawing::Size(80, 23);
            this->txtQty->Text = L"0.00";
            this->txtQty->ForeColor = Drawing::Color::Gray;
            this->txtQty->Enter += gcnew EventHandler(this, &MainForm::txtQty_Enter);
            this->txtQty->Leave += gcnew EventHandler(this, &MainForm::txtQty_Leave);

            this->btnQtyMinus = gcnew Button();
            this->btnQtyMinus->Text = L"-";
            this->btnQtyMinus->Location = Drawing::Point(170, 357);
            this->btnQtyMinus->Size = Drawing::Size(30, 24);
            this->btnQtyMinus->Click += gcnew EventHandler(this, &MainForm::OnQtyMinus);

            this->btnQtyPlus = gcnew Button();
            this->btnQtyPlus->Text = L"+";
            this->btnQtyPlus->Location = Drawing::Point(205, 357);
            this->btnQtyPlus->Size = Drawing::Size(30, 24);
            this->btnQtyPlus->Click += gcnew EventHandler(this, &MainForm::OnQtyPlus);

            Label^ lblPrice = gcnew Label();
            lblPrice->Text = L"Цена за 1 шт.:";
            lblPrice->Location = Drawing::Point(250, 360);
            lblPrice->Size = Drawing::Size(80, 23);

            this->txtPrice = gcnew TextBox();
            this->txtPrice->Location = Drawing::Point(335, 358);
            this->txtPrice->Size = Drawing::Size(80, 23);
            this->txtPrice->Text = L"0.00";
            this->txtPrice->ForeColor = Drawing::Color::Gray;
            this->txtPrice->Enter += gcnew EventHandler(this, &MainForm::txtPrice_Enter);
            this->txtPrice->Leave += gcnew EventHandler(this, &MainForm::txtPrice_Leave);

            this->btnPriceMinus = gcnew Button();
            this->btnPriceMinus->Text = L"-";
            this->btnPriceMinus->Location = Drawing::Point(420, 357);
            this->btnPriceMinus->Size = Drawing::Size(30, 24);
            this->btnPriceMinus->Click += gcnew EventHandler(this, &MainForm::OnPriceMinus);

            this->btnPricePlus = gcnew Button();
            this->btnPricePlus->Text = L"+";
            this->btnPricePlus->Location = Drawing::Point(455, 357);
            this->btnPricePlus->Size = Drawing::Size(30, 24);
            this->btnPricePlus->Click += gcnew EventHandler(this, &MainForm::OnPricePlus);

            this->btnIncome = gcnew Button();
            this->btnIncome->Location = Drawing::Point(510, 358);
            this->btnIncome->Size = Drawing::Size(80, 30);
            this->btnIncome->Text = L"Приход";
            this->btnIncome->BackColor = Drawing::Color::LightGreen;
            this->btnIncome->FlatStyle = System::Windows::Forms::FlatStyle::Flat;
            this->btnIncome->Click += gcnew EventHandler(this, &MainForm::OnIncome);

            this->btnOutcome = gcnew Button();
            this->btnOutcome->Location = Drawing::Point(600, 358);
            this->btnOutcome->Size = Drawing::Size(80, 30);
            this->btnOutcome->Text = L"Расход";
            this->btnOutcome->BackColor = Drawing::Color::LightCoral;
            this->btnOutcome->FlatStyle = System::Windows::Forms::FlatStyle::Flat;
            this->btnOutcome->Click += gcnew EventHandler(this, &MainForm::OnOutcome);

            this->btnHistory = gcnew Button();
            this->btnHistory->Location = Drawing::Point(690, 358);
            this->btnHistory->Size = Drawing::Size(80, 30);
            this->btnHistory->Text = L"История";
            this->btnHistory->BackColor = Drawing::Color::LightBlue;
            this->btnHistory->FlatStyle = System::Windows::Forms::FlatStyle::Flat;
            this->btnHistory->Click += gcnew EventHandler(this, &MainForm::OnHistory);

            this->btnAddCategory = gcnew Button();
            this->btnAddCategory->Location = Drawing::Point(12, 400);
            this->btnAddCategory->Size = Drawing::Size(40, 30);
            this->btnAddCategory->Text = L"+";
            this->btnAddCategory->BackColor = Drawing::Color::LightGreen;
            this->btnAddCategory->FlatStyle = System::Windows::Forms::FlatStyle::Flat;
            this->btnAddCategory->Font = gcnew Drawing::Font(L"Segoe UI", 12, FontStyle::Bold);
            this->btnAddCategory->Click += gcnew EventHandler(this, &MainForm::OnAddCategory);

            this->btnDeleteCategory = gcnew Button();
            this->btnDeleteCategory->Location = Drawing::Point(62, 400);
            this->btnDeleteCategory->Size = Drawing::Size(40, 30);
            this->btnDeleteCategory->Text = L"-";
            this->btnDeleteCategory->BackColor = Drawing::Color::LightCoral;
            this->btnDeleteCategory->FlatStyle = System::Windows::Forms::FlatStyle::Flat;
            this->btnDeleteCategory->Font = gcnew Drawing::Font(L"Segoe UI", 12, FontStyle::Bold);
            this->btnDeleteCategory->Click += gcnew EventHandler(this, &MainForm::OnDeleteCategory);

            Label^ lblCat = gcnew Label();
            lblCat->Text = L"Управление категориями:";
            lblCat->Location = Drawing::Point(110, 405);
            lblCat->Size = Drawing::Size(150, 23);

            this->lblResult = gcnew Label();
            this->lblResult->Location = Drawing::Point(12, 440);
            this->lblResult->Size = Drawing::Size(810, 70);
            this->lblResult->Font = gcnew Drawing::Font(L"Segoe UI", 10, FontStyle::Bold);
            this->lblResult->BorderStyle = System::Windows::Forms::BorderStyle::FixedSingle;
            this->lblResult->BackColor = Drawing::Color::LightGray;

            this->Controls->Add(this->dataGrid);
            this->Controls->Add(this->lblSelectedItem);
            this->Controls->Add(lblQty);
            this->Controls->Add(this->txtQty);
            this->Controls->Add(this->btnQtyMinus);
            this->Controls->Add(this->btnQtyPlus);
            this->Controls->Add(lblPrice);
            this->Controls->Add(this->txtPrice);
            this->Controls->Add(this->btnPriceMinus);
            this->Controls->Add(this->btnPricePlus);
            this->Controls->Add(this->btnIncome);
            this->Controls->Add(this->btnOutcome);
            this->Controls->Add(this->btnHistory);
            this->Controls->Add(this->btnAddCategory);
            this->Controls->Add(this->btnDeleteCategory);
            this->Controls->Add(lblCat);
            this->Controls->Add(this->lblResult);
        }

        void OnSelectionChanged(Object^ sender, EventArgs^ e) { UpdateSelectedItem(); }

        void txtQty_Enter(Object^ sender, EventArgs^ e) {
            if (txtQty->Text == L"0.00") { txtQty->Text = L""; txtQty->ForeColor = Drawing::Color::Black; }
        }
        void txtQty_Leave(Object^ sender, EventArgs^ e) {
            double val; if (!Double::TryParse(txtQty->Text, val) || txtQty->Text->Trim() == L"") { txtQty->Text = L"0.00"; txtQty->ForeColor = Drawing::Color::Gray; }
        }
        void txtPrice_Enter(Object^ sender, EventArgs^ e) {
            if (txtPrice->Text == L"0.00") { txtPrice->Text = L""; txtPrice->ForeColor = Drawing::Color::Black; }
        }
        void txtPrice_Leave(Object^ sender, EventArgs^ e) {
            double val; if (!Double::TryParse(txtPrice->Text, val) || txtPrice->Text->Trim() == L"") { txtPrice->Text = L"0.00"; txtPrice->ForeColor = Drawing::Color::Gray; }
        }

        void OnQtyMinus(Object^ sender, EventArgs^ e) { AdjustQuantity(-1.0); }
        void OnQtyPlus(Object^ sender, EventArgs^ e) { AdjustQuantity(1.0); }
        void OnPriceMinus(Object^ sender, EventArgs^ e) { AdjustPrice(-1.0); }
        void OnPricePlus(Object^ sender, EventArgs^ e) { AdjustPrice(1.0); }

        void OnIncome(Object^ sender, EventArgs^ e)
        {
            if (String::IsNullOrEmpty(selectedItem)) { lblResult->Text = L"Сначала выберите товар!"; return; }
            double qty, price;
            if (Double::TryParse(txtQty->Text, qty) && Double::TryParse(txtPrice->Text, price) && qty > 0 && price > 0)
            {
                engine->AddIncome(selectedItem, qty, price);
                SafeRefreshGrid();
                lblResult->Text = L"✓ Приход: " + selectedItem + L", " + qty.ToString() + L" ед. по " + price.ToString("0.00") + L" руб./шт.";
                txtQty->Text = L"0.00"; txtQty->ForeColor = Drawing::Color::Gray;
                txtPrice->Text = L"0.00"; txtPrice->ForeColor = Drawing::Color::Gray;
                UpdateSelectedItem();
            }
            else lblResult->Text = L"Ошибка: положительное количество и цена.";
        }

        void OnOutcome(Object^ sender, EventArgs^ e)
        {
            if (String::IsNullOrEmpty(selectedItem)) { lblResult->Text = L"Сначала выберите товар!"; return; }
            double qty;
            if (Double::TryParse(txtQty->Text, qty) && qty > 0)
            {
                if (engine->AddOutcome(selectedItem, qty))
                {
                    SafeRefreshGrid();
                    lblResult->Text = L"✓ Расход: " + selectedItem + L", " + qty.ToString() + L" ед.";
                    txtQty->Text = L"0.00"; txtQty->ForeColor = Drawing::Color::Gray;
                    UpdateSelectedItem();
                }
                else lblResult->Text = L"Недостаточно остатка для " + selectedItem;
            }
            else lblResult->Text = L"Ошибка: положительное количество.";
        }

        void OnHistory(Object^ sender, EventArgs^ e)
        {
            if (String::IsNullOrEmpty(selectedItem)) { lblResult->Text = L"Сначала выберите товар!"; return; }
            HistoryForm^ form = gcnew HistoryForm(selectedItem, engine);
            form->ShowDialog(this);
        }

        void OnAddCategory(Object^ sender, EventArgs^ e) { AddNewCategory(); }
        void OnDeleteCategory(Object^ sender, EventArgs^ e) { DeleteSelectedCategory(); }
    };
}
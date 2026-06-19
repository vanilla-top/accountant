#pragma once

#using <System.Windows.Forms.dll>
#using <System.Drawing.dll>
#using <System.Data.dll>

#include "InventoryEngine.h"

using namespace System;
using namespace System::Windows::Forms;
using namespace System::Drawing;
using namespace System::Collections::Generic;

namespace ProdTrack {

    public ref class HistoryForm : public Form
    {
    private:
        DataGridView^ dataGrid;
        Label^ lblTitle;

    public:
        HistoryForm(String^ itemName, InventoryEngine^ engine)
        {
            InitializeComponent(itemName, engine);
        }

    private:
        void InitializeComponent(String^ itemName, InventoryEngine^ engine)
        {
            this->Text = L"История операций: " + itemName;
            this->Size = Drawing::Size(800, 450);
            this->StartPosition = FormStartPosition::CenterParent;
            this->FormBorderStyle = System::Windows::Forms::FormBorderStyle::FixedSingle;
            this->MaximizeBox = false;

            lblTitle = gcnew Label();
            lblTitle->Text = L"Операции по товару: " + itemName;
            lblTitle->Location = Drawing::Point(12, 12);
            lblTitle->Size = Drawing::Size(760, 30);
            lblTitle->Font = gcnew Drawing::Font(L"Segoe UI", 12, FontStyle::Bold);

            dataGrid = gcnew DataGridView();
            dataGrid->Location = Drawing::Point(12, 50);
            dataGrid->Size = Drawing::Size(760, 350);
            dataGrid->AllowUserToAddRows = false;
            dataGrid->ReadOnly = true;
            dataGrid->AutoSizeColumnsMode = DataGridViewAutoSizeColumnsMode::Fill;
            dataGrid->BackgroundColor = Drawing::Color::White;

            this->Controls->Add(lblTitle);
            this->Controls->Add(dataGrid);

            LoadHistory(itemName, engine);
        }

        void LoadHistory(String^ itemName, InventoryEngine^ engine)
        {
            dataGrid->Columns->Clear();
            dataGrid->Columns->Add(L"Date", L"Дата и время");
            dataGrid->Columns->Add(L"Type", L"Тип");
            dataGrid->Columns->Add(L"Quantity", L"Количество");
            dataGrid->Columns->Add(L"UnitPrice", L"Цена / себест.");

            List<Transaction>^ history = engine->GetItemHistory(itemName);
            for each (Transaction t in history)
            {
                String^ type;
                if (t.Type == "income") type = L"ПРИХОД";
                else if (t.Type == "outcome") type = L"РАСХОД";
                else type = L"СОЗДАНИЕ";
                dataGrid->Rows->Add(t.Date, type, t.Quantity.ToString("0.00"), t.UnitPrice.ToString("0.00"));
            }

            if (history->Count == 0)
                dataGrid->Rows->Add(L"Нет операций", L"", L"", L"");
        }
    };
}
#pragma once

#using <System.dll>

using namespace System;
using namespace System::Collections::Generic;
using namespace System::IO;

namespace ProdTrack {

    public value struct Transaction
    {
        String^ Date;
        String^ Type;
        String^ ItemName;
        double Quantity;
        double UnitPrice;
    };

    public ref class InventoryEngine
    {
    private:
        String^ dataFolder;
        String^ transactionsPath;
        List<Transaction>^ transactions;

        void LoadTransactions()
        {
            transactions->Clear();
            if (!File::Exists(transactionsPath)) return;
            array<String^>^ lines = File::ReadAllLines(transactionsPath);
            for each (String ^ line in lines)
            {
                array<String^>^ parts = line->Split(',');
                if (parts->Length < 5) continue;
                Transaction t;
                t.Date = parts[0];
                t.Type = parts[1];
                t.ItemName = parts[2];
                t.Quantity = Double::Parse(parts[3]);
                t.UnitPrice = Double::Parse(parts[4]);
                transactions->Add(t);
            }
        }

        void SaveTransaction(Transaction t)
        {
            String^ line = t.Date + "," + t.Type + "," + t.ItemName + "," +
                t.Quantity.ToString() + "," + t.UnitPrice.ToString();
            File::AppendAllText(transactionsPath, line + Environment::NewLine);
        }

        void RewriteTransactionsFile()
        {
            File::WriteAllText(transactionsPath, "");
            for each (Transaction t in transactions)
            {
                String^ line = t.Date + "," + t.Type + "," + t.ItemName + "," +
                    t.Quantity.ToString() + "," + t.UnitPrice.ToString();
                File::AppendAllText(transactionsPath, line + Environment::NewLine);
            }
        }

        double GetCurrentStock(String^ itemName)
        {
            double stock = 0.0;
            for each (Transaction t in transactions)
            {
                if (t.ItemName == itemName)
                {
                    if (t.Type == "income") stock += t.Quantity;
                    else if (t.Type == "outcome") stock -= t.Quantity;
                }
            }
            return stock;
        }

        bool CategoryExists(String^ name)
        {
            for each (Transaction t in transactions)
                if (t.ItemName == name) return true;
            return false;
        }

    public:
        InventoryEngine(String^ folder)
        {
            dataFolder = folder;
            transactionsPath = dataFolder + "\\transactions.csv";
            if (!Directory::Exists(folder))
                Directory::CreateDirectory(folder);
            transactions = gcnew List<Transaction>();
            LoadTransactions();
        }

        bool AddCategory(String^ name)
        {
            if (CategoryExists(name)) return false;
            Transaction t;
            t.Date = DateTime::Now.ToString("yyyy-MM-dd HH:mm:ss");
            t.Type = "create";
            t.ItemName = name;
            t.Quantity = 0.0;
            t.UnitPrice = 0.0;
            SaveTransaction(t);
            transactions->Add(t);
            return true;
        }

        bool DeleteCategory(String^ name)
        {
            List<Transaction>^ newList = gcnew List<Transaction>();
            for each (Transaction t in transactions)
                if (t.ItemName != name) newList->Add(t);
            transactions = newList;
            RewriteTransactionsFile();
            return true;
        }

        void AddIncome(String^ name, double qty, double price)
        {
            Transaction t;
            t.Date = DateTime::Now.ToString("yyyy-MM-dd HH:mm:ss");
            t.Type = "income";
            t.ItemName = name;
            t.Quantity = qty;
            t.UnitPrice = price;
            SaveTransaction(t);
            transactions->Add(t);
        }

        bool AddOutcome(String^ name, double qty)
        {
            double stock = GetCurrentStock(name);
            if (stock < qty - 0.0001) return false;

            Transaction t;
            t.Date = DateTime::Now.ToString("yyyy-MM-dd HH:mm:ss");
            t.Type = "outcome";
            t.ItemName = name;
            t.Quantity = qty;

            double cost = 0.0;
            double remaining = qty;
            for each (Transaction inc in transactions)
            {
                if (inc.Type == "income" && inc.ItemName == name && remaining > 0)
                {
                    double take = Math::Min(remaining, inc.Quantity);
                    cost += take * inc.UnitPrice;
                    remaining -= take;
                }
            }
            t.UnitPrice = (qty > 0) ? cost / qty : 0.0;
            SaveTransaction(t);
            transactions->Add(t);
            return true;
        }

        void GetStockInfo(String^ name, double% stock, double% avgCost)
        {
            stock = GetCurrentStock(name);
            double totalValue = 0.0;
            double totalQty = 0.0;
            for each (Transaction t in transactions)
            {
                if (t.Type == "income" && t.ItemName == name)
                {
                    totalValue += t.Quantity * t.UnitPrice;
                    totalQty += t.Quantity;
                }
            }
            avgCost = (totalQty > 0) ? totalValue / totalQty : 0.0;
        }

        List<Transaction>^ GetItemHistory(String^ name)
        {
            List<Transaction>^ history = gcnew List<Transaction>();
            for each (Transaction t in transactions)
                if (t.ItemName == name) history->Add(t);
            return history;
        }

        List<String^>^ GetAllItemNames()
        {
            List<String^>^ names = gcnew List<String^>();
            for each (Transaction t in transactions)
                if (!names->Contains(t.ItemName))
                    names->Add(t.ItemName);
            return names;
        }
    };
}
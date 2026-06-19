#pragma comment(linker, "/SUBSYSTEM:WINDOWS /ENTRY:mainCRTStartup")

#include "MainForm.h"

using namespace System;
using namespace System::Windows::Forms;
using namespace System::Diagnostics;
using namespace Microsoft::Win32;

public ref class DemoDialog : public Form
{
private:
    Label^ lblMessage;
    LinkLabel^ lnkTelegram;
    Button^ btnOK;

public:
    DemoDialog(int remainingDays)
    {
        this->Text = L"Счетовод - Демо-версия";
        this->FormBorderStyle = System::Windows::Forms::FormBorderStyle::FixedDialog;
        this->StartPosition = FormStartPosition::CenterScreen;
        this->Size = Drawing::Size(460, 220);
        this->MaximizeBox = false;
        this->MinimizeBox = false;

        lblMessage = gcnew Label();
        lblMessage->Text = L"Вы используете демо-версию приложения \"Счетовод\".\n"
            L"До окончания срока действия осталось: " + remainingDays.ToString() + L" дн.\n\n"
            L"Присоединяйтесь к нашему Telegram-каналу:";
        lblMessage->Location = Drawing::Point(20, 20);
        lblMessage->Size = Drawing::Size(400, 80);
        lblMessage->Font = gcnew Drawing::Font(L"Segoe UI", 10);

        lnkTelegram = gcnew LinkLabel();
        lnkTelegram->Text = L"https://t.me/+VqtzSyPBLO8wOTAy";
        lnkTelegram->Location = Drawing::Point(20, 105);
        lnkTelegram->Size = Drawing::Size(400, 25);
        lnkTelegram->Font = gcnew Drawing::Font(L"Segoe UI", 10, Drawing::FontStyle::Underline);
        lnkTelegram->LinkColor = Drawing::Color::Blue;
        lnkTelegram->ActiveLinkColor = Drawing::Color::Red;
        lnkTelegram->LinkClicked += gcnew LinkLabelLinkClickedEventHandler(this, &DemoDialog::OnLinkClicked);

        btnOK = gcnew Button();
        btnOK->Text = L"OK";
        btnOK->Location = Drawing::Point(180, 150);
        btnOK->Size = Drawing::Size(75, 30);
        btnOK->DialogResult = System::Windows::Forms::DialogResult::OK;
        btnOK->Click += gcnew EventHandler(this, &DemoDialog::OnOk);

        this->Controls->Add(lblMessage);
        this->Controls->Add(lnkTelegram);
        this->Controls->Add(btnOK);
    }

    void OnLinkClicked(Object^ sender, LinkLabelLinkClickedEventArgs^ e)
    {
        Process::Start(lnkTelegram->Text);
    }

    void OnOk(Object^ sender, EventArgs^ e)
    {
        this->Close();
    }
};

DateTime GetFirstRunDate()
{
    RegistryKey^ key = Registry::CurrentUser->OpenSubKey("Software\\Schetovod", true);

    if (key == nullptr)
    {
        key = Registry::CurrentUser->CreateSubKey("Software\\Schetovod");
        DateTime now = DateTime::Now;
        key->SetValue("FirstRun", now.ToString());
        key->Close();
        return now;
    }
    else
    {
        String^ firstRunStr = safe_cast<String^>(key->GetValue("FirstRun"));
        key->Close();
        if (firstRunStr == nullptr)
        {
            return GetFirstRunDate();
        }
        return DateTime::Parse(firstRunStr);
    }
}

[STAThread]
int main()
{
    Application::EnableVisualStyles();
    Application::SetCompatibleTextRenderingDefault(false);

    DateTime firstRun = GetFirstRunDate();
    TimeSpan daysPassed = DateTime::Now - firstRun;
    int days = daysPassed.Days;

    if (days >= 30)
    {
        MessageBox::Show(
            L"Срок действия демо-версии истёк.\n"
            L"Пожалуйста, обратитесь к разработчику для получения полной версии.",
            L"Счетовод - Демо-версия истекла",
            MessageBoxButtons::OK,
            MessageBoxIcon::Stop
        );
        return 0;
    }

    int remainingDays = 30 - days;

    DemoDialog^ dialog = gcnew DemoDialog(remainingDays);
    dialog->ShowDialog();

    Application::Run(gcnew ProdTrack::MainForm());
    return 0;
}
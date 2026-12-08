#include <iostream>
#include <fstream>
#include <sstream>
#include <windows.h>
using namespace std;

string toString(double val) {
    ostringstream oss;
    oss << val;
    return oss.str();
}

string toString(int val) {
    ostringstream oss;
    oss << val;
    return oss.str();
}

class Account {
public:
    int accNo, pin, attempts;
    char name[50];
    double balance, dailyWithdraw;

    void create() {
        cout << "\nEnter Account Number: ";
        cin >> accNo;
        cout << "Enter Name: ";
        cin >> name;
        cout << "Set PIN: ";
        cin >> pin;
        cout << "Enter Initial Balance: ";
        cin >> balance;
        attempts = 0;
        dailyWithdraw = 0;
    }

    void display() {
        cout << "\n====================================";
        cout << "\n Account No : " << accNo;
        cout << "\n Name       : " << name;
        cout << "\n Balance    : Rs." << balance;
        cout << "\n====================================\n";
    }
};

void loading() {
    cout << "\nProcessing";
    for (int i = 0; i < 3; i++) {
        cout << ".";
        Sleep(400);
    }
    cout << endl;
}

void logTransaction(int accNo, string msg) {
    ofstream file((toString(accNo) + ".txt").c_str(), ios::app);
    file << msg << endl;
}

void miniStatement(int accNo) {
    ifstream file((toString(accNo) + ".txt").c_str());
    string lines[100];
    int count = 0;
    while (getline(file, lines[count])) count++;
    cout << "\n===== LAST 5 TRANSACTIONS =====\n";
    for (int i = max(0, count - 5); i < count; i++)
        cout << lines[i] << endl;
}

void createAccount() {
    Account a;
    a.create();

    ofstream file("bank.dat", ios::binary | ios::app);
    file.write((char*)&a, sizeof(a));
    file.close();

    loading();
    cout << "Account Created Successfully!\n";
}

void transfer(Account& sender, streampos senderPos, fstream& file) {
    int receiverAcc;
    double amt;

    cout << "Enter Receiver Acc No: ";
    cin >> receiverAcc;

    if (receiverAcc == sender.accNo) {
        cout << "Cannot transfer to same account!\n";
        return;
    }

    cout << "Enter Amount: ";
    cin >> amt;

    if (amt <= 0) { cout << "Invalid amount!\n"; return; }
    if (amt > sender.balance) { cout << "Insufficient Balance!\n"; return; }

    // Find receiver
    Account receiver;
    streampos receiverPos = -1;

    file.seekg(0, ios::beg);
    while (file.read((char*)&receiver, sizeof(receiver))) {
        if (receiver.accNo == receiverAcc) {
            receiverPos = file.tellg() - (streampos)sizeof(receiver);
            break;
        }
    }

    if (receiverPos == (streampos)-1) {
        cout << "Receiver account not found!\n";
        return;
    }

    // Deduct from sender
    sender.balance -= amt;
    file.seekp(senderPos);
    file.write((char*)&sender, sizeof(sender));
    file.flush();
    logTransaction(sender.accNo, "Transferred Rs." + toString(amt) + " to Acc " + toString(receiverAcc));

    // Add to receiver
    file.seekg(receiverPos);
    file.read((char*)&receiver, sizeof(receiver));
    receiver.balance += amt;
    file.seekp(receiverPos);
    file.write((char*)&receiver, sizeof(receiver));
    file.flush();
    logTransaction(receiverAcc, "Received Rs." + toString(amt) + " from Acc " + toString(sender.accNo));

    loading();
    cout << "Transfer Successful! New Balance: Rs." << sender.balance << "\n";
}

void login() {
    int acc, pin;
    cout << "\nEnter Account No: ";
    cin >> acc;

    fstream file("bank.dat", ios::binary | ios::in | ios::out);
    if (!file) {
        cout << "No accounts found. Please create an account first.\n";
        return;
    }

    Account a;
    streampos pos = -1;

    file.seekg(0, ios::beg);
    while (file.read((char*)&a, sizeof(a))) {
        if (a.accNo == acc) {
            pos = file.tellg() - (streampos)sizeof(a);
            break;
        }
    }

    if (pos == (streampos)-1) {
        cout << "Account not found\n";
        file.close();
        return;
    }

    if (a.attempts >= 3) {
        cout << "Account Locked!\n";
        file.close();
        return;
    }

    cout << "Enter PIN: ";
    cin >> pin;

    if (pin != a.pin) {
        a.attempts++;
        cout << "Wrong PIN! Attempts left: " << (3 - a.attempts) << "\n";
        file.seekp(pos);
        file.write((char*)&a, sizeof(a));
        file.close();
        return;
    }

    a.attempts = 0;
    a.dailyWithdraw = 0;
    file.seekp(pos);
    file.write((char*)&a, sizeof(a));

    cout << "\nLogin Successful!\n";

    int choice;
    do {
        cout << "\n====================================";
        cout << "\n            USER MENU";
        cout << "\n====================================\n";
        cout << "1. Deposit\n2. Withdraw\n3. Transfer\n4. Details\n5. Mini Statement\n6. Add Interest\n7. Exit\n";
        cout << "Enter choice: ";
        cin >> choice;

        // Always re-read latest data
        file.seekg(pos);
        file.read((char*)&a, sizeof(a));

        switch (choice) {
        case 1: {
            double amt;
            cout << "Enter amount: ";
            cin >> amt;
            if (amt <= 0) { cout << "Invalid amount!\n"; break; }
            a.balance += amt;
            file.seekp(pos);
            file.write((char*)&a, sizeof(a));
            file.flush();
            logTransaction(a.accNo, "Deposited Rs." + toString(amt));
            loading();
            cout << "Deposited! New Balance: Rs." << a.balance << "\n";
            break;
        }
        case 2: {
            double amt;
            cout << "Enter amount: ";
            cin >> amt;
            if (amt <= 0) { cout << "Invalid amount!\n"; break; }
            if (a.dailyWithdraw + amt > 10000)
                cout << "Daily Limit Exceeded!\n";
            else if (amt > a.balance)
                cout << "Insufficient Balance\n";
            else {
                a.balance -= amt;
                a.dailyWithdraw += amt;
                file.seekp(pos);
                file.write((char*)&a, sizeof(a));
                file.flush();
                logTransaction(a.accNo, "Withdrawn Rs." + toString(amt));
                loading();
                cout << "Withdrawn! New Balance: Rs." << a.balance << "\n";
            }
            break;
        }
        case 3: {
            transfer(a, pos, file);
            break;
        }
        case 4: a.display(); break;
        case 5: miniStatement(a.accNo); break;
        case 6: {
            double interest = a.balance * 0.03;
            a.balance += interest;
            file.seekp(pos);
            file.write((char*)&a, sizeof(a));
            file.flush();
            cout << "Interest Added: Rs." << interest << "\n";
            cout << "New Balance: Rs." << a.balance << "\n";
            logTransaction(a.accNo, "Interest Rs." + toString(interest));
            break;
        }
        case 7: cout << "\nLogged out!\n"; break;
        default: cout << "Invalid choice\n";
        }

    } while (choice != 7);

    file.close();
}

int main() {
    int choice;
    do {
        cout << "\n\n====================================";
        cout << "\n    BANK MANAGEMENT SYSTEM";
        cout << "\n====================================\n";
        cout << "1. Create Account\n2. Login\n3. Exit\n";
        cout << "Enter choice: ";
        cin >> choice;

        switch (choice) {
        case 1: createAccount(); break;
        case 2: login(); break;
        case 3: break;
        default: cout << "Invalid choice\n";
        }

    } while (choice != 3);

    cout << "\nThank You for Using Our Bank!\n";
    return 0;
}
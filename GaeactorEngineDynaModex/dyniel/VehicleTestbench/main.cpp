#include "MainWindowTestVehiclePursuit.h"

#include <QApplication>
#include <QFile>

#include <QInputDialog>


class TestVehiclePursuitApplication : public QApplication
{
public:
    TestVehiclePursuitApplication(int& argc, char** argv)
        : QApplication(argc, argv)
    {
        {
            QFile f(":/common_style/style.qss");
            if (!f.exists())
            {
                printf("Unable to set stylesheet, file not found\n");
            }
            else
            {
                f.open(QFile::ReadOnly | QFile::Text);
                QTextStream ts(&f);
                setStyleSheet(ts.readAll());
            }
        }
        {
            QFont f("Microsoft YaHei");
            this->setFont(f);
        }
    }
    ~TestVehiclePursuitApplication(){}

public:
    virtual bool notify(QObject * receiver, QEvent * event)
    {
        try
        {
            return QApplication::notify( receiver, event );
        }
        catch (...)
        {
            return false;
        }
    }
};

int main(int argc, char *argv[])
{
    TestVehiclePursuitApplication a(argc, argv);

    // popup a dialog to select the mode, server or client
    bool asServer = false;
    {
        bool ok;
        QStringList items;
        items << "Server" << "Client";
        QString item = QInputDialog::getItem(nullptr, "Select Mode", "Server or Client", items, 0, false, &ok);
        if (ok && !item.isEmpty())
        {
            if (item == "Server")
            {
                asServer = true;
            }
            else if (item == "Client")
            {
                asServer = false;
            }
        }
    }

    MainWindowTestVehiclePursuit w;
    w.init(asServer);
    w.show();
    return a.exec();
}

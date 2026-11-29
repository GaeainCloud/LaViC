#include "MainWindowDynEditor.h"

#include <QApplication>
#include <QLocale>
#include <QTranslator>
#include <QFile>
#include <QTextStream>

class DynEditorApplication : public QApplication
{
public:
    DynEditorApplication(int& argc, char** argv)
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
    ~DynEditorApplication(){}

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
    DynEditorApplication a(argc, argv);

    QTranslator translator;
    const QStringList uiLanguages = QLocale::system().uiLanguages();
    for (const QString &locale : uiLanguages) {
        const QString baseName = "DynEditor_" + QLocale(locale).name();
        if (translator.load(":/i18n/" + baseName)) {
            a.installTranslator(&translator);
            break;
        }
    }
    MainWindowDynEditor w;
    w.show();
    return a.exec();
}

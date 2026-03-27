#include<QApplication>
#include<QLabel>
#include<QString>

int main(int argc, char *argv[])
{
    qunsetenv("GTK_PATH");
    qunsetenv("GTK_EXE_PREFIX");
    qunsetenv("GIO_MODULE_DIR");
    qunsetenv("GTK_IM_MODULE_FILE");
    qunsetenv("LOCPATH");
    qunsetenv("GSETTINGS_SCHEMA_DIR");

    QApplication app(argc, argv);
    QLabel* label=new QLabel();
    label->setAlignment(Qt::AlignCenter);
    QString message=QString::fromStdString("Hello, Qt!");
    label->setText(message);
    label->resize(400, 200);
    label->show();
    app.exec();
    return 0;
}
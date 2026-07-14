#ifndef DOC_H
#define DOC_H

#include <QWidget>

namespace Ui {
class doc;
}

class doc : public QWidget
{
    Q_OBJECT

public:
    explicit doc(QWidget *parent = nullptr);
    ~doc();
    void showContact();

    void showSfDoc();
private:
    Ui::doc *ui;
};

#endif // DOC_H

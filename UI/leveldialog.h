#ifndef LEVELDIALOG_H
#define LEVELDIALOG_H

#include "viewlevel.h"

#include <QDataWidgetMapper>
#include <QDialog>

namespace Ui {
class LevelDialog;
}

class LevelDialog : public QDialog
{
	Q_OBJECT

public:
	explicit LevelDialog(QWidget *parent = nullptr);
	~LevelDialog();

private:
	Ui::LevelDialog *ui;

	//TrSetModel * m_profile;
	ViewLevel * m_level;
	QDataWidgetMapper * m_mapper;
};

#endif // LEVELDIALOG_H

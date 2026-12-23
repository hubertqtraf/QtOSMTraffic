#include "leveldialog.h"
#include "ui_leveldialog.h"

LevelDialog::LevelDialog(QWidget *parent)
	: QDialog(parent)
	, ui(new Ui::LevelDialog)
{
	m_level = new ViewLevel(parent);
	ui->setupUi(this);

	if(m_level->setDataByFile("test.xml"))
	{
		m_mapper = new QDataWidgetMapper(this);
		ui->treeView->setModel(m_level);
		m_mapper->setModel(m_level);
	}
}

LevelDialog::~LevelDialog()
{
	delete ui;
}

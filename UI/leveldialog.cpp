/******************************************************************
 * project:	OSM Traffic
 *
 * (C)		Schmid Hubert 2026
 ******************************************************************/

/*
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version 2
 * of the License, or (at your option) any later version.

 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.

 * You should have received a copy of the GNU General Public License
 * along with this program; if not, see
 * <https://www.gnu.org/licenses/>.
 */

#include "leveldialog.h"
#include "tr_defs.h"
#include "ui_leveldialog.h"

#include <QFileDialog>

LevelDialog::LevelDialog(QWidget *parent)
	: QDialog(parent)
	, ui(new Ui::LevelDialog)
{
	m_level = new ViewLevel(parent);
	ui->setupUi(this);
	connect(ui->treeWidget, &QTreeWidget::itemDoubleClicked, this, &LevelDialog::onTreeWidgetItemDoubleClicked);

	ui->treeWidget->setHeaderLabel("Tile");
	ui->treeWidget->setColumnCount(1);
	new QTreeWidgetItem(ui->treeWidget, { tr("current").arg(0) });
	for (int i = 0; i <= 20; ++i)
		new QTreeWidgetItem(ui->treeWidget, { tr("level: %1").arg(i) });

	ui->tableWidget->setRowCount(10);
	ui->tableWidget->setColumnCount(2);

	connect(ui->buttonBox, &QDialogButtonBox::clicked, this, &LevelDialog::onButtonBoxClicked);
}

LevelDialog::~LevelDialog()
{
	delete ui;
}

void LevelDialog::onButtonBoxClicked(QAbstractButton *button)
{
	enum QDialogButtonBox::StandardButton std = ui->buttonBox->standardButton(button);
	if(std == QDialogButtonBox::Ok)
	{
		//m_ok_clicked = true;
		accept();
	}
	if(std == QDialogButtonBox::Open)
	{
		QString fileName = QFileDialog::getOpenFileName(this, tr("Open Tree File"),
									/*m_path.path()*/"./", tr("Tree File (*.xml)"));
		if(fileName.isEmpty())
		{
			QFileDialog dialog;
			dialog.setFileMode(QFileDialog::AnyFile);
			fileName = dialog.getSaveFileName(NULL, "Create New File","","");

			if(fileName.isEmpty())
			{
				// Warnig...
				return;
			}
		}
		if(m_level->setDataByFile(fileName))
		{
			m_mapper = new QDataWidgetMapper(this);
			ui->treeView->setModel(m_level);
			m_mapper->setModel(m_level);
		}
		//QFileInfo info(fileName);
		//m_path = info.dir();
		ui->treeWidget->setWindowFilePath(fileName);
		this->setWindowTitle("Level (" + fileName + ")");
		//read(fileName);*/
	}
}


void LevelDialog::onTreeWidgetItemDoubleClicked(QTreeWidgetItem *item, int column)
{
	if(item == nullptr)
		return;
	QVariant text = item->data(column, Qt::DisplayRole);
	if(text.toString() == "current")
	{

	}
	else
	{
		QStringList list = text.toString().split(' ');
		if(list.size() != 2)
			return;
		TR_INF << list[1];
	}
	TR_INF << text;
}

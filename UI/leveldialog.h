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

#ifndef LEVELDIALOG_H
#define LEVELDIALOG_H

#include "viewlevel.h"

#include <QAbstractButton>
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

private slots:
	void onButtonBoxClicked(QAbstractButton *button);

	void onTreeWidgetItemDoubleClicked(QTreeWidgetItem *item, int column);

private:
	Ui::LevelDialog *ui;

	ViewLevel * m_level;
	QDataWidgetMapper * m_mapper;
};

#endif // LEVELDIALOG_H

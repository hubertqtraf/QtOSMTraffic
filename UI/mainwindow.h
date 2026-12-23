/******************************************************************
 * project:	OSM Traffic
 *
 * (C)		Schmid Hubert 2024-2026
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

#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include "profiledialog.h"
#include "trdispoptiondialog.h"
#include "tiledialog.h"
#include "trmapview.h"
#include "trnetdock.h"
#include "fileoptions.h"
#include "nodestype.h"
#include "about.h"
#include "parkingdlg.h"
#include "leveldialog.h"

#include <QMainWindow>
#include <QScrollArea>
#include <qprogressbar.h>
#include <tr_import_osm.h>

#define DEF_MASK TR_MASK_SELECT_LINK|TR_MASK_CLASS_FILTER|0x0000000000090000

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
	Q_OBJECT

public:
	MainWindow(QWidget *parent = nullptr);
	~MainWindow();

	void loadFile(const QString &file);

private slots:
	void on_actionOpen_triggered();

	void on_actionExit_triggered();

	void on_actionPrint_triggered();

	void on_actionSVG_triggered();

	void on_actionrefresh_triggered();

	void on_actionReset_triggered();

	void on_actionZoon_in_triggered();

	void on_actionZoom_out_triggered();

	void on_actionRuler_changed();

	void on_actionTiles_triggered();

	void on_actionAntialiasing_triggered(bool checked);

	void on_actionAboutQt_triggered();

	void on_actionAbout_triggered();

	void on_actionConfigure_triggered();

	void on_actionFonts_triggered();

	void on_loadWorld(const QString &filename, int shift);

	void on_updateWorld();

	void on_actionOptions_triggered();

	void on_actionDirectories_triggered();

	void on_actionTracking_toggled(bool tracking);

	void on_actionNodes_triggered();

	void on_actionParking_triggered();

	void onActionLevelsTriggered();

public slots:
	void on_updateNetOptions(uint64_t flags);

	void on_updateFileOptions();

	void on_updateLayerView();

	/** return from thread (loading the files) */
	void on_handleResults(const TrGeoObject ** obj);

private:
	Ui::MainWindow *ui;

	QProgressBar * m_progress;

	QScrollArea * view;
	TrMapView * m_map_view;

	ProfileDialog * m_profile_dlg;
	LevelDialog * m_level_dlg;
	FileOptions * m_file_options;
	TrDispOptionDialog * m_disp_option;
	TileDialog * m_tiles_dlg;
	NodesType * m_nodes_type;
	ParkingDlg * m_parking_dlg;
	About * m_about;

	TrNetDock * m_net_option;
	QDockWidget * m_net_dock;
	QDockWidget * m_element_dock;

	QFont m_font;

	void writeSettings();
	void readSettings();
};
#endif // MAINWINDOW_H

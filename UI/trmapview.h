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

#ifndef TRMAPVIEW_H
#define TRMAPVIEW_H

#include "tr_canvas.h"
#include "tr_document.h"
#include "trnodedock.h"
#include "trlinkdock.h"
#include "ruler.h"
#include "tr_progess_thread.h"
#include "tilewidget.h"
//#include <QSvgGenerator>
#include <QDockWidget>
#include <QWidget>
#include <QScrollArea>


class TrMapView : public TrCanvas
{
	Q_OBJECT
private:
	uint64_t m_pos_select;

	static int sm_move;

	TrDocument m_doc;
	TrZoomMap m_zoom_ref;
	Qt::MouseButton m_move_pressed;
	QPoint m_selected_point;
	TrGeoObject * m_selected;
	QMap<QString, QStringList> m_list;

	void paint(QPainter * p);
	TrPoint getWorldPoint(const QPoint & pt);
	TrGeoObject * selectObject(const TrPoint & pt, uint64_t & pos, uint64_t flag);

	QDockWidget * m_elementDock;
	QScrollArea * m_linkScrollArea;
	TrLinkDock * m_dockLink;

	TrProgress * m_fileProgress;
	Ruler * m_ruler;
	TileWidget * m_tile;

protected:
	void resizeEvent(QResizeEvent *);

public:
	TrMapView(QWidget *parent);
	~TrMapView();

	TrNodeDock * m_dockNode;

	TrDocument & getDocument();
	TileWidget *getTile();

	TrGeoObject * getSelected();

	void initObjects(uint64_t ctrl);

	void setLoadedFlag(bool loaded);

	bool doTracking();
	void setTracking(bool enable);

	void showRuler(bool enable);

	void setElementDock(QDockWidget * dock);

	void recalcExtRect();
	void resetZoom();
	void zoomChange(double value, const QPoint pt, int limit);
	void zoomChange(bool dir);
	QVector<double> getWorldRect();

	void shiftChange(QPoint mv_pt);

	bool notifyCoor(const QPoint pt, int mode, Qt::MouseButton button);
	bool notifyPress(const QPoint pt, Qt::MouseButton button);
	bool notifyMove(const QPoint pt, Qt::MouseButton button);
	bool notifyRelease(const QPoint pt, Qt::MouseButton button);
	bool notifyClick(const QPoint,  int mode, Qt::MouseButton button);
	bool notifyWheel(const QPoint, int a, int b);
	bool notifyRectSelect(const QRect & r, Qt::MouseButton button);

	void setSettingsData(QStringList modes, QStringList layers);

	//void paintSvg(QSvgGenerator &generator);

	void loadDocByThread(const QString & filename, int type, QProgressBar * bar);

	void addList(const QStringList &list, const QString &name);

	void connectListToNet();

public slots:
	void on_handleResults(const TrGeoObject **obj);

	/** react on on key */
	void on_Key(QKeyEvent* key);

	void on_nextTile(int x, int y);

signals:
	void sendMessage(const QString, int);
	void loadResult(const TrGeoObject **obj);
};

#endif // TRMAPVIEW_H

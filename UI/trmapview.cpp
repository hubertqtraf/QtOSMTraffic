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

#include "trmapview.h"

#include <tr_map_net.h>

#include <qpainter.h>

int TrMapView::sm_move = 20;

TrMapView::TrMapView(QWidget *parent)
	: TrCanvas(parent)
	, m_pos_select(TR_NO_VALUE)
	, m_showSelected(false)
	, m_move_pressed(Qt::NoButton)  // TODO: check the default, was '0'
	, m_selected_point{0,0}
	, m_selected(nullptr)
	, m_elementDock(nullptr)
	, m_dockLink(nullptr)
	, m_fileProgress(nullptr)
	, m_dockNode(nullptr)
{
	m_dockLink = new TrLinkDock(m_elementDock);
	m_linkScrollArea = new QScrollArea(m_elementDock);
	m_linkScrollArea->setWidget(m_dockLink);
	m_linkScrollArea->setGeometry(m_dockLink->geometry());
	m_linkScrollArea->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);

	//m_dockLink->setVisible(false);
	m_linkScrollArea->setVisible(false);
	m_dockNode = new TrNodeDock(parent);
	m_dockNode->setVisible(false);

	//m_fileProgress = new TrProgress();

	m_ruler = new Ruler(this);
	m_tile = new TileWidget(this);
	m_tile->setDocument(&m_doc);

	connect(m_tile, &TileWidget::posChanged, this, &TrMapView::on_nextTile);

	setMouseTracking(true);
}

TrMapView::~TrMapView()
{
	if(m_fileProgress != nullptr)
	{
		// TODO: check
		//m_fileProgress->quit();
		//m_fileProgress->wait();
	}
}

TrDocument &TrMapView::getDocument()
{
	return m_doc;
}

TileWidget * TrMapView::getTile()
{
	return m_tile;
}

void TrMapView::setSettingsData(QStringList modes, QStringList layers)
{
	// TODO: from profile...
	//const QStringList layers = {"road", "poi"};
	//TR_INF << layers << modes;
	for (int i = 0; i < modes.size(); ++i)
	{
		//TR_INF << modes.at(i) << layers;
		m_doc.addOrderByType(modes.at(i), layers);
	}
}

void TrMapView::initObjects(uint64_t ctrl)
{
	m_doc.init(m_zoom_ref, ctrl);
}

void TrMapView::setLoadedFlag(bool loaded)
{
	m_doc.m_is_loaded = true;
}

bool TrMapView::doTracking()
{
	return hasMouseTracking();
}

void TrMapView::setTracking(bool enable)
{
	setMouseTracking(enable);
}

void TrMapView::showRuler(bool enable)
{
	m_ruler->showRuler(enable);
}

void TrMapView::setElementDock(QDockWidget * dock)
{
	m_elementDock = dock;
}

void TrMapView::paint(QPainter *p)
{
	// control the tile creation
	if((m_tile->m_active) && (m_doc.m_is_loaded))
	{
		m_tile->paint(p);
		return;
	}
	if(m_doc.m_is_loaded)
	{
		p->setRenderHint(QPainter::Antialiasing, m_antialiasing);
		if(m_showSelected && (m_selected != nullptr))
		{
			m_selected->draw(m_zoom_ref, p, 0);
			m_showSelected = false;
		}
		else
			m_doc.draw(m_zoom_ref, p, 0);
		m_ruler->paint(p);
	}
	else
	{
		p->setPen(Qt::blue);
		p->setFont(QFont("Arial", 30));
		p->drawText(rect(), Qt::AlignCenter, "Load a OSM Document");
	}
}

/*void TrMapView::paintSvg(QSvgGenerator & generator)
{
	QPainter painter;
	painter.begin(&generator);
	m_doc.draw(m_zoom_ref, &painter, 0);
	painter.end();
}*/

void TrMapView::recalcExtRect()
{

	TR_MSG << QString::number(m_doc.getSurroundRectVal(0),'f', 2) <<
		QString::number(m_doc.getSurroundRectVal(1),'f', 2) <<
		QString::number(m_doc.getSurroundRectVal(2),'f', 2) <<
		QString::number(m_doc.getSurroundRectVal(3),'f', 2); // << "edit_objects" << m_layerMap.size();

	TR_MSG << "m_base.setSurroundingRect";
	m_doc.setSurroundingRect();

	m_zoom_ref.setVisibleWorld(m_doc.getSurroundRectVal(0), m_doc.getSurroundRectVal(1),
	m_doc.getSurroundRectVal(2), m_doc.getSurroundRectVal(3));
	m_zoom_ref.zoom2Rect();

	m_ruler->init(m_zoom_ref);
	update();
	TR_MSG << m_doc.getSurroundRectVal(0) << m_doc.getSurroundRectVal(1) <<
		m_doc.getSurroundRectVal(2) << m_doc.getSurroundRectVal(3);
	m_tile->recalcExtRect();
}

void TrMapView::resetZoom()
{
	m_zoom_ref.setVisibleWorld(m_doc.getSurroundRectVal(0),
		m_doc.getSurroundRectVal(1),
		m_doc.getSurroundRectVal(2),
		m_doc.getSurroundRectVal(3));
	m_zoom_ref.zoom2Rect();
	update();
}

void TrMapView::zoomChange(bool dir)
{
	QPoint pt;
	pt.setX(static_cast <int>((width()/2.0)));
	pt.setY(static_cast <int>((height()/2.0)));
	if(dir)
		zoomChange(0.8, pt, 0);
	else
		zoomChange(1.2, pt, 0);
}

QVector<double> TrMapView::getWorldRect()
{
	QVector<double> rect;
	TrPoint left = m_zoom_ref.getVisibleWorld(true);
	TrPoint right = m_zoom_ref.getVisibleWorld(false);
	rect.append(left.x/100000);
	rect.append(right.x/100000);
	rect.append(left.y/100000);
	rect.append(right.y/100000);
	return rect;
}

void TrMapView::shiftChange(QPoint mv_pt)
{
	QPoint pt;
	pt.setX(static_cast <int>((width()/2.0)));
	pt.setY(static_cast <int>((height()/2.0)));

	m_zoom_ref.setScreenDimension(width(), height());
	m_zoom_ref.moveToPoint(pt.x() + mv_pt.x(), pt.y() + mv_pt.y());
	update();
}

void TrMapView::zoomChange(double value, const QPoint pt, int limit)
{
	emit sendMessage("coor", 0);
	m_zoom_ref.setScreenDimension(width(), height());
	m_zoom_ref.moveToPoint(pt.x(), pt.y(), value);

	m_ruler->init(m_zoom_ref);

	update();
}

void TrMapView::resizeEvent(QResizeEvent *)
{
	m_zoom_ref.setScreenDimension(width(), height());
	m_zoom_ref.zoom2Rect();
	QPoint size;
	size.setX(10);
	size.setY(height() - 50);
	m_ruler->setBasePoint(size);
	m_ruler->init(m_zoom_ref);
}

TrPoint TrMapView::getWorldPoint(const QPoint & pt)
{
	TrPoint wpt;

	wpt.x = TR_POINT_V(pt.x());
	wpt.y = TR_POINT_V(pt.y());
	m_zoom_ref.getPoint(&wpt.x, &wpt.y);

	return wpt;
}

bool TrMapView::notifyCoor(const QPoint pt, int mode, Qt::MouseButton button)
{
	return false;
}

void TrMapView::connectListToNet()
{
	TrMapList * obj_list = dynamic_cast<TrMapList *>(m_doc.getLayerObjectByName("poi"));
	TrMapNet * net = dynamic_cast<TrMapNet *>(m_doc.getLayerObjectByName("road"));
	if(net != nullptr)
	{
		net->init(m_zoom_ref, TR_INIT_GEOMETRY | TR_INIT_CON_TO_LIST, obj_list);
	}
}

TrGeoObject * TrMapView::selectObject(const TrPoint & pt, uint64_t & pos, uint64_t flag)
{
	TrGeoObject * sobj = nullptr;

	uint64_t link_pos = pos;
	// layers are class net ('road', 'rail', 'stream') and class list ('poi')
	//TR_INF << m_doc.getSelectionLayer();

	TrMapList * obj_list = dynamic_cast<TrMapList *>(m_doc.getLayerObjectByName("poi"));
	if(obj_list != nullptr)
	{
		pos = obj_list->findSelect(m_zoom_ref, pt, TR_NO_VALUE);
		if(pos != TR_NO_VALUE)
		{
			sobj = obj_list->getObject(pos);
			if(sobj != nullptr)
				return sobj;
		}
	}
	// find net elements
	TrMapNet * net = dynamic_cast<TrMapNet *>(m_doc.getLayerObjectByName("road"));
	if(net == nullptr)
		return sobj;

	TrMapList * list = net->getNetList(flag, true);
	if(list == nullptr)
		return sobj;

	pos = link_pos;
	pos = net->findSelect(m_zoom_ref, pt, pos, flag);

	if(pos == TR_NO_VALUE)
	{
		pos = net->findSelect(m_zoom_ref, pt, pos, flag);
		//TR_MSG << "no result";
	}
	if(pos != TR_NO_VALUE)
	{
		sobj = list->getObject(pos);
	}
	return sobj;
}


bool TrMapView::notifyPress(const QPoint pt, Qt::MouseButton button)
{
	if(!m_doc.m_is_loaded)
		return false;
	TrPoint dpt = getWorldPoint(pt);
	m_move_pressed = button;
	emit sendMessage("coor: lon " + TR_COOR_VAL(dpt.x) + "; lat " + TR_COOR_VAL(dpt.y), 0);
	return true;
}

bool TrMapView::notifyMove(const QPoint pt, Qt::MouseButton button)
{
	if(!m_doc.m_is_loaded)
		return false;
	TrPoint dpt = getWorldPoint(pt);
	if(m_move_pressed == 0)
		emit sendMessage("coor: lon " + TR_COOR_VAL(dpt.x) + "; lat " + TR_COOR_VAL(dpt.y), 0);
	if(m_select_box.isRubber())
	{
		TrPoint spt;
		QPoint qpt = m_select_box.getStart();
		spt.x = qpt.x();
		spt.y = qpt.y();
		m_zoom_ref.getPoint(&spt.x, &spt.y);

		m_zoom_ref.getPoint(&dpt.x, &dpt.y);
		emit sendMessage("move coor: " + TR_COOR(spt) + " - " + TR_COOR(dpt), 0);
	}
	else
	{
		if(m_move_pressed)
		{
			QPoint diff = m_select_box.diff();
			//TR_MSG << diff.x() << " | " << diff.y();
			m_zoom_ref.setMove(diff.x(), diff.y());
		}
	}
	update();
	return true;
}

bool TrMapView::notifyRelease(const QPoint pt, Qt::MouseButton button)
{
	if(!m_doc.m_is_loaded)
		return false;
	m_move_pressed = Qt::NoButton;  // TODO: check the default, was '0'
	if(m_select_box.isRubber())
	{
		m_select_box.setZoomRect(m_zoom_ref);
		m_select_box.setHide();
		m_ruler->init(m_zoom_ref);
	}
	else
	{
		m_zoom_ref.setMove(0,0);
		m_zoom_ref.moveToPoint(static_cast <int>((width()/2.0)) - (pt.x() - m_select_box.getStart().x()),
		static_cast <int>((height()/2.0)) + (pt.y() - m_select_box.getStart().y()));
		m_zoom_ref.zoom2Rect();
	}
	return false;
}

bool TrMapView::notifyClick(const QPoint qpt, int mode, Qt::MouseButton button)
{
	TrPoint pt = getWorldPoint(qpt);
	uint64_t pos = TR_NO_VALUE;
	m_dockLink->setData(nullptr);
	m_dockNode->setData(nullptr);
	m_selected_point = qpt;

	if(m_selected != nullptr)
	{
		m_selected->removeMask(TR_MASK_SELECTED);
		m_selected = nullptr;
	}

	if(button == Qt::NoButton)
	{
		return false;
	}

	TrGeoObject * pobj = selectObject(pt, pos, TR_MASK_SELECT_POINT);
	if((pobj != nullptr) && (m_dockNode != nullptr))
	{
		TrGeoPoint * point = dynamic_cast<TrGeoPoint *>(pobj);
		{
			if(point != nullptr)
			{
				m_elementDock->setWidget(m_dockNode);
				pobj->setMask(TR_MASK_SELECTED);
				m_selected = pobj;
				m_dockNode->setData(point);
				//m_showSelected = true;
				update();
				return(true);
			}
		}
	}
	else
	{
		if(m_dockNode != nullptr)
			m_dockNode->setData(nullptr);
		if(m_dockLink != nullptr)
			m_dockLink->setData(nullptr);
	}

	pos = m_pos_select;
	pobj = selectObject(pt, pos, TR_MASK_SELECT_LINK);
	if(pobj != nullptr)
	{
		m_selected = pobj;
		m_selected->setMask(TR_MASK_SELECTED);
		m_elementDock->setWidget(m_linkScrollArea);
		m_dockLink->setData(pobj);
		m_pos_select = pos;
	}
	update();
	return false;
}

bool TrMapView::notifyWheel(const QPoint, int a, int b)
{
	return false;
}

bool TrMapView::notifyRectSelect(const QRect &r, Qt::MouseButton button)
{
	return false;
}

void TrMapView::addList(const QStringList & list, const QString & name)
{
	m_list[name] = list;
}

void TrMapView::loadDocByThread(const QString & filename, int type, QProgressBar *bar)
{
	if(bar == nullptr)
		return;

	//TrGeoObject * obj = m_map_view->getLayerByName("world");

	m_fileProgress = new TrProgress();
	m_fileProgress->setProgressBar(bar);
	m_fileProgress->setDocument(&m_doc, type, 0);
	m_fileProgress->addList(m_list);

	if(m_doc.m_is_loaded)
	{
		m_doc.clean();
	}

	m_fileProgress->start();

	m_doc.setFileName(filename);

	connect(m_fileProgress, &TrProgress::resultReady, this, &TrMapView::on_handleResults);
	connect(m_fileProgress, SIGNAL(finished()), m_fileProgress, SLOT(deleteLater()));
	bar->setRange(0,100);
	bar->setValue(2);
}


void TrMapView::on_handleResults(const TrGeoObject **obj)
{
	emit loadResult(obj);
}

void TrMapView::on_Key(QKeyEvent *key)
{
	//TR_INF << key;

	if(key->key() == Qt::Key_Left)
	{
		QPoint pt(-sm_move, 0);
		shiftChange(pt);
	}
	if(key->key() == Qt::Key_Right)
	{
		QPoint pt(sm_move, 0);
		shiftChange(pt);
	}
	if(key->key() == Qt::Key_Up)
	{
		QPoint pt(0, sm_move);
		shiftChange(pt);
	}
	if(key->key() == Qt::Key_Down)
	{
		QPoint pt(0, -sm_move);
		shiftChange(pt);
	}
	if(key->text() == " ")
		notifyClick(m_selected_point, 0, Qt::LeftButton);
	if(key->text() == "+")
		zoomChange(true);
	if(key->text() == "-")
		zoomChange(false);
}

void TrMapView::on_nextTile(int x, int y)
{
	if(m_tile->getRect().size() < 4)
		return;

	m_tile->m_background = m_background;

	if(m_tile->resetX(x,y))
		return;

	QString path = m_tile->getTilePath(x, y);
	emit sendMessage(path +  + " (" + QString::number(m_tile->m_per) + "%)", 0);
	m_tile->setLevelPath(x);
	m_tile->createPngImageByPath(path);
	--y;
	m_tile->recalcExtRect(x, y);
}

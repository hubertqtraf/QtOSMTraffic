/******************************************************************
 *
 * @short	data import in OSM format
 *
 * project:	Trafalgar/Osm
 *
 * class:	TrImportOsmStream
 * superclass:	QXmlDefaultHandler
 * modul:	tr_import_osm_stream.cc
 *
 * system:	UNIX/LINUX
 * compiler:	gcc
 *
 * beginning:	1.2024
 *
 * @author	Schmid Hubert (C)2024-2026
 *
 * history:
 *
 ******************************************************************/

/* The trafalgar package is free software.  You may redistribute it
   and/or modify it under the terms of the GNU General Public License as
   published by the Free Software foundation; either version 2, or (at your
   option) any later version.

   The GNU trafalgar package is distributed in the hope that it will be
   useful, but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
   General Public License for more details.

   You should have received a copy of the GNU General Public License along
   with the trafalgar package; see the file COPYING.  If not, write to
   the Free Software Foundation, Inc., 51 Franklin St., Fifth Floor,
   Boston, MA 02110-1301, USA. */


#include "osm_load_rel.h"

#include "tr_import_osm_stream.h"
#include "tr_import_osm.h"
#include <tr_prof_class_def.h>

#include <QtCore/qfile.h>

TrImportOsmStream::TrImportOsmStream(const QString & name)
	: QObject()
	, TrGeoObject()
	, m_mode(0)
	, m_id(0)
	, m_point{0.0,0.0}
{
	m_filename = name;
}

TrImportOsmStream::TrImportOsmStream()
	: QObject()
	, TrGeoObject()
	, m_mode(0)
	, m_id(0)
{
}

TrImportOsmStream::~TrImportOsmStream()
{
	//m_poly_points.clear();
}

bool TrImportOsmStream::addName(QMap<QString, name_set> & name_map, const QString & name, uint64_t & act_id)
{
	if(name_map.contains(name))
	{
		name_map[name].number++;
		return false;
	}
	name_set set;
	set.id = act_id;
	set.number = 1;
	name_map[name] = set;
	return true;
}

bool TrImportOsmStream::osmRead(World_t & world)
{
	QFile file(m_filename);
	if (!file.open(QFile::ReadOnly | QFile::Text))
	{
		// TODO: cleanup
		return false;
	}

	int size = file.size();
	int val = 1;

	QXmlStreamReader xml;

	xml.setDevice(&file);

	while (!xml.atEnd())
	{
		xml.readNext();
		if(xml.isStartElement())
		{
			if(xml.name().toString() == "osm")
			{
				QXmlStreamAttributes attrs = xml.attributes();
				//readTrackPoint(attrs);
				world.act_name_idx = 1;
			}
			if(xml.name().toString() == "node")
			{
				QXmlStreamAttributes attrs = xml.attributes();
				readNodePoint(attrs);
			}
			if(xml.name().toString() == "way")
			{
				QXmlStreamAttributes attrs = xml.attributes();
				//TR_INF << m_tags;
				readWay(attrs);
				//m_tags.clear();
			}
			if(xml.name().toString() == "relation")
			{
				TrImportOsmRel rel_read;
				Relation rel;
				if(rel_read.osmRelationRead(xml, m_waylist, rel))
				{
					// for "multipolygon" -> "face" object
					//TR_INF << "MULTI_POLY: " << rel.isMultiPolyRing();
					if(rel.isMultiPolyRing() > 0)
					{
						rel.resetPolyRing(m_waylist);
						addRelation(rel);
					}
				}
			}
			if(xml.name().toString() == "tag")
			{
				QXmlStreamAttributes attrs = xml.attributes();
				readTag(attrs);
			}
			if(xml.name().toString() == "nd")
			{
				bool ok;
				QXmlStreamAttributes attrs = xml.attributes();
				int64_t ref = attrs.value("ref").toLongLong(&ok);
				if(ref < 0)
					ref = abs(ref);
				if(ok)
					m_way_reflist.append(static_cast<uint64_t>(ref));
			}
		}
		if(xml.isEndElement())
		{
			if(xml.name().toString() == "osm")
			{
				closeOsm(world);
			}
			if(xml.name().toString() == "node")
			{
				closeNode(world.m_name_map, world.act_name_idx, world.m_point_name_map);
			}
			if(xml.name().toString() == "way")
			{
				//TR_INF << "close way" << m_tags;
				closeWay(world.m_name_map, world.act_name_idx, world.m_point_name_map);
				m_id = 0;
				m_tags.clear();
			}
			if(xml.name().toString() == "relation")
			{
				//closeRelation();
			}
			if(xml.name().toString() == "tag")
			{
			}
			if(xml.name().toString() == "nd")
			{
			}
			size -= 90;
			if(size > 0)
			{
				int pos = (int)(20 * (1.0 - ((float)size/(float)file.size())));
				if(pos > val)
				{
					val = pos;
					emit valueBarChanged(pos);
					//TR_INF << val << pos;
				}
			}
		}
	}
	if (xml.hasError())
	{
		TR_ERR << xml.errorString();
		// do error handling
		return false;
	}
	this->setSurroundingRect();
	file.close();
	return true;
}

QMap<uint64_t, Point_t> & TrImportOsmStream::getNodeMap()
{
	return m_nodelist;
}

QVector<Rel_t> & TrImportOsmStream::getRelationList()
{
	return m_rellist;
}

bool TrImportOsmStream::appendFacePoint(uint64_t id, TrMapFace & face)
{
	TrPoint pt;

	if(!m_nodelist.contains(id))
		return false;
	pt.x = (m_nodelist[id].x/100.0);
	pt.y = (m_nodelist[id].y/100.0);

	face.appendPolyPoint(pt);
	return true;
}

bool TrImportOsmStream::appendMultiWayPoint(Way_t & way, QVector<QVector<uint64_t>> & rings)
{
	if(!rings.size())
	{
		QVector<uint64_t> ring;
		rings.append(ring);
		// add points
		for(int i = 0; i<way.n_nd_id; i++)
			rings[0].append(way.nd_id[i]);
		//TR_INF << "init W:" << way.nd_id[0] << way.nd_id[way.n_nd_id -1];
		return false;
	}
	for(int i = 0; i<(rings.size()); i++)
	{
		if(rings[i].size() > 1)
		{
			uint64_t w_id_1 = way.nd_id[0];
			uint64_t w_id_2 = way.nd_id[way.n_nd_id -1];
			if(rings[i][rings[i].size()-1] == w_id_1)
			{
				if(rings[i][0] == w_id_1)
				{
					//TR_INF << "F: " << rings[i][0] << w_id_1;
					return true;
				}
				for(int j = 0; j<way.n_nd_id; j++)
					rings[i].append(way.nd_id[j]);
			}
			if(rings[i][0] == w_id_2)
			{
				if(rings[i][rings[i].size()-1] == w_id_2)
				{
					//TR_INF << "B: " << rings[i][rings[i].size()-1] << w_id_2;
					return true;
				}
				for(int j = 1; j<way.n_nd_id; j++)
				{
					rings[i].insert(0, way.nd_id[way.n_nd_id - (j+1)]);
				}
			}
			//TR_INF << "R:" << i << rings[i][0] << rings[i][rings[i].size()-1] << "W:" << w_id_1 << w_id_2;
			// way first = ring first ... etc.
		}
	}
	return false;
}

TrMapFace *  TrImportOsmStream::createFaceByReal(QVector<int64_t> &data, Rel_t & rel, int64_t id)
{
	TrMapFace * face = new TrMapFace;
	face->appendPolygon(0);
	for(int j = 0; j<data.size(); j++)
	{
		appendFacePoint(data[j], *face);
	}
	uint64_t type = (rel.flags & 0x0000000000f00000) >> 12;
	face->setType((rel.flags & 0x000000000000000f) | type);
	face->setDrawType((rel.flags >> 24) | 0xf000);
	//face_list.append(face);
	data.clear();
	return face;
}

bool TrImportOsmStream::setRel2Face(Rel_t  & rel, QVector<TrMapFace *> & face_list)
{
	Relation test_rel;
	for(uint32_t i = 0; i< rel.r_count; i++)
	{
		if(rel.members[i].flags & (REL_MEM_ROLE_OUT | REL_MEM_ROLE_IN))
		{
			if(m_waylist.contains(rel.members[i].id))
			{
				if(!test_rel.testRing(m_waylist[rel.members[i].id]))
				{
				}
			}
		}
	}
	int64_t start = -1;
	int64_t w_key = -1;
	QVector<int64_t> data;

	for(uint32_t i = 0; i< rel.r_count; i++)
	{
		w_key = rel.members[i].id;
		if(rel.members[i].flags & (REL_MEM_ROLE_OUT | REL_MEM_ROLE_IN))
		{
			if(m_waylist.contains(rel.members[i].id))
			{
				bool dir = test_rel.selectRingData(w_key, start);
				if(w_key > 0)
					start = test_rel.fillRingData(m_waylist[w_key], data, start, dir);
				if(TrImportOsm::s_osm_filter_mask & OSM_MASK_FILTER_REL)
				{
					if(test_rel.m_border.size() == 1)
					{
						// TODO: getRelationOption
						TrMapFace * face = createFaceByReal(data, rel, 0);
						face_list.append(face);
						return true;
					}
					if((start == -1) && (data.size()))
					{
						// TODO: getRelationOption
						TrMapFace * face = createFaceByReal(data, rel, 0);
						face_list.append(face);
					}
				}
				if(data.size() && (data.first() == data.last()))
				{
					TrMapFace * face = createFaceByReal(data, rel, 0);
					face_list.append(face);
					start = -1;
				}
			}
		}
	}
	return true;
}


bool TrImportOsmStream::setRel2Face2(Rel_t & rel, QVector<TrMapFace *> & face_list)
{
	bool show = true;

	QVector<QVector<uint64_t>> rings;
	for(uint32_t i = 0; i< rel.r_count; i++)
	{
		if(rel.members[i].flags & (REL_MEM_ROLE_OUT | REL_MEM_ROLE_IN))
		{
			if(m_waylist.contains(rel.members[i].id))
			{
				Way_t way = m_waylist[rel.members[i].id];

				// one way -> closed ring
				if(way.nd_id[0] == way.nd_id[way.n_nd_id -1])
				{
					TrMapFace * face = new TrMapFace;
					face->appendPolygon(0);
					for(int j = 0; j<way.n_nd_id; j++)
					{
						appendFacePoint(way.nd_id[j], *face);
					}
					//                                   4000100103
					uint64_t type = (rel.flags & 0x0000000000f00000) >> 12;
					//TR_INF << "--> type: " << HEX << type << rel.flags << (rel.flags >> 24);
					face->setType((rel.flags & 0x000000000000000f) | type);
					face->setDrawType((rel.flags >> 24) | 0xf000);

					face_list.append(face);
					//TR_INF << way.nd_id[0] << way.nd_id[way.n_nd_id -1] << *face;
				}
				// multi way ring
				else
				{
					appendMultiWayPoint(way, rings);
				}
			}
			else
			{
				//TR_INF << rel.members[i].id << "not found";
				show = false;
			}
		}
	}
	if((!show) && (m_mode & 0x01))
		return false;
	for(int i = 0; i<rings.size(); i++)
	{
		//TR_INF << rings[i].size();
		TrMapFace * face = new TrMapFace;
		face->appendPolygon(0);
		for(int j = 0; j<rings[i].size(); j++)
		{
			appendFacePoint(rings[i][j], *face);
		}
		uint64_t type = (rel.flags & 0x0000000000f00000) >> 12;
		face->setType((rel.flags & 0x000000000000000f) | type);
		face->setDrawType((rel.flags >> 24) | 0xf000);
		face_list.append(face);
	}
	//TR_INF << rings.size();
	return true;
}

void TrImportOsmStream::createRelFaces(QVector<TrMapFace *> & face_list, uint8_t mode)
{
	m_mode = mode;
	for (int i = 0; i<m_rellist.size(); i++)
	{
		setRel2Face(m_rellist[i], face_list); //Rel_t
	}
}

bool TrImportOsmStream::init(const TrZoomMap& zoom, uint64_t contr, TrGeoObject* obj)
{
	return false;
}

bool TrImportOsmStream::setSurroundingRect()
{
	return false;
}


void TrImportOsmStream::readTag(const QXmlStreamAttributes &attributes)
{
	QString key = attributes.value("k").toString();
	QString value = attributes.value("v").toString();
	if(m_tags.contains(key))
	{
		TR_WRN << "double use: " << key << value;
	}
	else
	{
		m_tags[key] = value;
	}
}

void TrImportOsmStream::readNodePoint(const QXmlStreamAttributes &attributes)
{
	bool ok;

	//<node id="134" version="1" lon="11.50333" lat="48.12541"/>
	int64_t id = attributes.value("id").toLongLong(&ok);
	if(!ok)
		TR_WRN << "integer fault" << attributes.value("id");
	if(id < 0)
		m_id = static_cast<uint64_t>(abs(id));
	else
		m_id = static_cast<uint64_t>(id);
	m_point.x = attributes.value("lon").toDouble(&ok) * TR_COOR_FACTOR;
	if(!ok)
		TR_WRN << "float fault" << attributes.value("lon");
	m_point.y = attributes.value("lat").toDouble(&ok) * TR_COOR_FACTOR;
	if(!ok)
		TR_WRN << "float fault" << attributes.value("lat");
}

void TrImportOsmStream::closeNode(QMap<QString, name_set> & name_map,
        uint64_t & act_id, QMap<uint64_t, QString> & n_map)
{
	Point_t point;

	point.x = static_cast<int32_t>(m_point.x * 100.0);
	point.y = static_cast<int32_t>(m_point.y * 100.0);
	point.id = m_id;

	point.pt_type = 0;
	point.pt_data = 0;

	if(m_tags.contains("highway"))
	{
		uint64_t code = TrImportOsmRel::getHighwayPointClass(m_tags["highway"]);
		if(code)
		{
			point.pt_type = code;
		}
	}
	if(m_tags.contains("railway"))
	{
		uint64_t code = TrImportOsmRel::getRailwayPointClass(m_tags["railway"]);
		if(code)
		{
			point.pt_type = code;
		}
	}
	if(m_tags.contains("aerialway"))
	{
		// TODO: aerialway nodes
	}
	if(m_tags.contains("natural"))
	{
		uint64_t code = TrImportOsmRel::getNaturalClass(m_tags["natural"], true);
		if(code)
		{
			if((code & TYPE_POI_N_PEAK) == TYPE_POI_N_PEAK)
			{
				QString ele = m_tags["ele"];
				point.pt_data = ele.toInt();
			}
			if((code & TYPE_POI_N_TREE) == TYPE_POI_N_TREE)
			{
				point.pt_data = 100;	// diameter [dm]
				if(m_tags.contains("diameter_crown"))
				{
					bool ok;
					point.pt_data = (m_tags["diameter_crown"].toDouble(&ok) * 10);
					if(ok == false)
						point.pt_data = 0;
				}
			}
			point.pt_type = code;
		}
	}
	if(m_tags.contains("amenity"))
	{
		uint64_t code = TrImportOsmRel::getAmenityClass(m_tags["amenity"], true);
		if(code)
		{
			point.pt_type = code;
			//act_world->node_flags & (TYPE_FILTER | 0xffffffff00000000);
		}
	}
	if(m_tags.contains("power"))
	{
		uint64_t code = TrImportOsmRel::getPowerClass(m_tags["power"], true);
		if(code)
		{
			if(m_tags["power"] == "generator")
			{
				QStringList list;
				list = m_tags["generator:output:electricity"].split(' ');
				if(list.size())
				{
					if(list[0] == "yes")
					{
						point.pt_data = 1;
					}
					else
					{
						double kw = list[0].toDouble();
						point.pt_data = kw * 1000;
					}
				}
				else
					point.pt_data = 0;

				if(m_tags.contains("generator:source"))
				{
					code |= TrImportOsmRel::getPowerSource(m_tags["generator:source"], true);
				}
			}
			point.pt_type = code;
		}
		//TR_INF << "node power" << code;
	}
	if(m_tags.contains("shop"))
	{
		uint64_t code = TrImportOsmRel::getShopClass(m_tags["shop"]);
		if(code)
		{
			point.pt_type = code;
		}
	}
	if(m_tags.contains("barrier"))
	{
		uint64_t code = TrImportOsmRel::getBarrierClass(m_tags["barrier"]);
		if(code)
		{
			// TODO: dummy!
			//way.type = TYPE_ROAD | 12;
		}
	}
	//<tag k='tourism' v='artwork' />
	//<tag k='healthcare' v='pharmacy' />
	//<tag k='leisure' v='fitness_centre' />

	if(m_tags.contains("name"))
	{
		// TODO: double use: n_map <> name_map
		n_map[point.id] = m_tags["name"];
		if(addName(name_map, m_tags["name"], act_id))
		{
			act_id++;
		}
	}

	if(m_id > 0)
	{
		if(m_nodelist.contains(m_id))
		{
			TR_WRN << "double use:" << m_id;
		}
		else
		{
			m_nodelist[m_id] = point;
		}
	}

	m_id = 0;
	m_point.x = 0;
	m_point.y = 0;

	m_tags.clear();
}

void TrImportOsmStream::readWay(const QXmlStreamAttributes &attributes)
{
	bool ok;
	m_way_reflist.clear();
	int64_t id = attributes.value("id").toLongLong(&ok);
	if(id < 0)
	{
		m_id = static_cast<uint64_t>(abs(id));
	}
	else
		m_id = static_cast<uint64_t>(id);
	if(!ok)
		TR_WRN << "integer fault" << attributes.value("id");
}


void TrImportOsmStream::addPoiFromWay(QMap<QString, name_set> & name_map, uint64_t & act_id, QMap<uint64_t, QString> & n_map, uint64_t code)
{
	if(!m_way_reflist.size())
	{
		return;
	}
	uint64_t nd_id = m_way_reflist[0];
	m_nodelist[nd_id].pt_type = code;

	if(m_tags.contains("name"))
	{
		if(addName(name_map, m_tags["name"], act_id))
		{
			act_id++;
			n_map[nd_id] = m_tags["name"];
		}
	}
}

void TrImportOsmStream::closeWay(QMap<QString, name_set> & name_map, uint64_t & act_id, QMap<uint64_t, QString> & n_map)
{
	Way_t way;
	way.id = m_id;
	way.name_id = 0;
	way.nd_id = nullptr;
	way.n_nd_id = 0;
	way.type = 0;
	// uint16_t type;
	// 1 road, 2 rail, ...
	// uint16_t data;
	// data: class 0x001f , dir << 9 (0-2)
	way.lanes = 0;
	// lanes: lanes 7, lanesF << 16 lanesB << 24
	way.parking = 0;
	way.width = 0;
	way.placement = 0;

	// TODO: tmp...
	//way.type = TYPE_ROAD | 1;
	//rd_class = osm2_world.ways[i].type & 0x000000000000000f;

	if(m_tags.contains("highway"))
	{
		uint64_t code = getClass(m_tags["highway"]);
		if(code)
		{
			way.type = TYPE_ROAD | code;
		}
		else
		{
			if(m_tags["area"] == "yes")
			{
				if(m_tags["highway"] == "pedestrian")
					way.type = FLAG_FEATURE_AERA | FIELD_TRAFFIC | TYPE_NATURAL;
				if(m_tags["highway"] == "bus_stop")
					way.type = FLAG_FEATURE_AERA | FIELD_TRAFFIC | TYPE_NATURAL;
				if(m_tags["highway"] == "elevator")
					way.type = FLAG_FEATURE_AERA | FIELD_TRAFFIC | TYPE_NATURAL;
				//<tag k='area' v='yes' />
				// check 'area' tag
				// bus_stop -> 'area'
			}
			else
			{
				if(m_tags["highway"] == "pedestrian")
					way.type = 0x000000000000000E | TYPE_ROAD;
			}

		}
		//TR_INF << HEX << code;
	}
	if(m_tags.contains("area:highway"))
	{
		way.type = FLAG_FEATURE_AERA | FIELD_AREA_ROAD | TYPE_NATURAL;
	}

	if(m_tags.contains("climbing"))
	{
		// TODO: set 'climbing' to 'highway->step', create new road type?
		way.type = 0x000000000000000D | TYPE_ROAD;
	}

	if(m_tags.contains("railway"))
	{
		uint64_t code = TrImportOsmRel::getRailWayClass(m_tags["railway"]);
		if(code)
		{
			way.type = TYPE_RAIL | code;
		}
	}

	if(m_tags.contains("aerialway"))
	{
		// code: rail/cable
		way.type = TYPE_RAIL | 0x00000000000000C0;
	}

	if(m_tags.contains("power"))
	{
		uint64_t code = TrImportOsmRel::getPowerClass(m_tags["power"], false);
		way.type = code;
	}

	if(m_tags.contains("barrier"))
	{
		uint64_t code = TrImportOsmRel::getBarrierClass(m_tags["barrier"]);
		if(code)
		{
			// TODO: dummy!
			way.type = TYPE_ROAD | 12;
		}
	}

	if(m_tags.contains("building"))
	{
		// TODO: use: 'building:part'?

		uint64_t code = TrImportOsmRel::getBuildingClass(m_tags["building"]);
		if(m_tags.contains("tourism"))
		{
			// other: wilderness_hut, chalet, ...
			if((m_tags["tourism"] == "alpine_hut") && (m_tags.contains("name")))
			{
				way.type = TYPE_BUILDING | code;
				addPoiFromWay(name_map, act_id, n_map, TYPE_PUBLIC | POI_ALPINE);
				code = 0;
			}
		}
		if(code)
		{
			way.type = TYPE_BUILDING | code;
			if(m_tags.contains("name"))
				addPoiFromWay(name_map, act_id, n_map, way.type);
		}
	}

	if(m_tags.contains("building:part"))
	{
		uint64_t code = TrImportOsmRel::getBuildingClass(m_tags["building:part"]);
		way.type = TYPE_BUILDING | code;
	}

	if(m_tags.contains("landuse"))
	{
		uint64_t code = TrImportOsmRel::getLanduseClass(m_tags["landuse"]);
		if(code)
		{
			way.type = TYPE_LANDUSE | code;
		}
	}

	if(m_tags.contains("leisure"))
	{
		uint64_t code = TrImportOsmRel::getLeisureClass(m_tags["leisure"]);
		way.type = code;
	}

	if(m_tags.contains("natural"))
	{
		uint64_t code = TrImportOsmRel::getNaturalClass(m_tags["natural"], false);
		if(code)
		{
			way.type = code; //TYPE_NATURAL | code;
		}
	}

	if(m_tags.contains("amenity"))
	{
		uint64_t code = TrImportOsmRel::getAmenityClass(m_tags["amenity"], false);
		if(code)
		{
			if(way.type | TYPE_BUILDING)
			{
				// TODO, double use -> check...
				//addPoiFromWay(name_map, act_id, n_map, code);
			}
			else
				way.type = code;
		}
	}

	if(m_tags.contains("waterway"))
	{
		uint64_t code = TrImportOsmRel::getWaterWayClass(m_tags["waterway"]);
		if(code)
		{
			way.type = code;
		}
	}

	if(m_tags.contains("oneway"))
	{
		uint64_t one = getDir(m_tags["oneway"]) << 32;
		if(!((way.type >> 32) & 0x03))
			way.type |= one;
		//world_->way_flags |= one;
	}

	if(m_tags.contains("placement"))
	{
		/*way.type &= 0xfffffffffffffff0;
		//way.type |= 0x0008;
		way.type |= 0x0001;*/
		way.placement = static_cast<uint8_t>(getPlacement(m_tags["placement"]));
		//TR_INF << HEX << "Placement" << way.placement << m_tags["placement"] << way.type;
		/*if(way.placement & 0x02)
		{
			way.type &= 0xfffffffffffffff0;
			way.type |= 0x0007;
		}
		if(way.placement & 0x01)
		{
			way.type &= 0xfffffffffffffff0;
			way.type |= 0x0008;
		}*/
	}
	if(m_tags.contains("placement:forward"))
	{
		way.placement = static_cast<uint8_t>(getPlacement(m_tags["placement:forward"]));
		way.type &= 0xfffffffffffffff0;
		way.type |= 0x0008;
	}

	if(m_tags.contains("junction"))
	{
		uint64_t one = getDir(m_tags["junction"]) << 32;
		if(!((way.type >> 32) & 0x03))
			way.type |= one;
	}

	if(m_tags.contains("width"))
	{
		way.width = 0;
		bool ok = false;
		double width = m_tags["width"].toDouble(&ok);
		if(ok)
		{
			way.width = static_cast<uint32_t>(width * 1000);
		}
		//TR_INF << m_tags["width"] << way.width;
	}

	QString full_name;
	if(m_tags.contains("name"))
	{
		full_name = m_tags["name"];
	}
	if(m_tags.contains("name:en"))
	{
		//TR_INF << "E" << m_tags["name:en"];
	}
	if(m_tags.contains("ref"))
	{
		if(full_name.size())
			full_name += "/";
		full_name += m_tags["ref"];
	}

	if(addName(name_map, full_name, act_id))
	{
		way.name_id = act_id;
		act_id++;
	}
	else
	{
		way.name_id = name_map[full_name].id;
	}

	// exp: <tag k='parking:left:orientation' v='parallel' />
	uint64_t park_code = getParking();
	if(park_code)
	{
		way.parking = park_code;
	}
	way.lanes = static_cast<uint32_t>(getLanes());
	if(!way.lanes)
		way.lanes = 1;

	way.nd_id = (uint64_t*)malloc(sizeof(uint64_t) * m_way_reflist.size());
	memset(way.nd_id, 0x00, sizeof(uint64_t) * m_way_reflist.size());
	for(int64_t i = 0; i<m_way_reflist.size(); i++)
	{
		way.nd_id[i] = m_way_reflist[i];
	}
	way.n_nd_id = m_way_reflist.size();
	//memcpy(act_way->nd_id, world->tmp_id_buf,
	//sizeof(uint64_t) * act_way->n_nd_id);

	if(m_id > 0)
	{
		if(m_waylist.contains(m_id))
		{
			TR_WRN << "double use:" << m_id;
		}
		else
		{
			m_waylist[m_id] = way;
		}
	}
}

void TrImportOsmStream::closeOsm(World_t & world)
{
#ifdef OSM_C_FILTER
	world.info.way.count = static_cast<uint64_t>(m_waylist.size());
	if((world.ways = (Way_t *)malloc(sizeof(Way_t) * world.info.way.count)) == nullptr)
	{
		return;
	}
	memset(world.ways, 0x00, sizeof(Way_t) * world.info.way.count);
#else
	world.way_count = static_cast<uint64_t>(m_waylist.size());
	if((world.ways = (Way_t *)malloc(sizeof(Way_t) * world.way_count)) == nullptr)
	{
		return;
	}
	memset(world.ways, 0x00, sizeof(Way_t) * world.way_count);
#endif

	int index = 0;
	for (auto i = m_waylist.cbegin(), end = m_waylist.cend(); i != end; ++i)
	{
		Way_t way = i.value();
		//memcpy(world.ways + (index * sizeof(Way_t)), &way, sizeof(Way_t));
		world.ways[index].id = way.id;
		world.ways[index].type = way.type;
		/*if(way.n_nd_id)
		{
			world.ways[index].nd_id = (uint64_t*)malloc(sizeof(uint64_t) * way.n_nd_id);
			memcpy(world.ways[index].nd_id, way.nd_id, sizeof(uint64_t) * way.n_nd_id);
			free(way.nd_id);
			way.nd_id = nullptr;
		}*/
		world.ways[index].nd_id = way.nd_id;
		world.ways[index].n_nd_id = way.n_nd_id;
		world.ways[index].lanes = way.lanes;
		world.ways[index].width = way.width;
		world.ways[index].name_id = way.name_id;
		world.ways[index].parking = way.parking;
		world.ways[index].placement = way.placement;
		index++;
	}
#ifdef OSM_C_FILTER
	world.info.node.count = static_cast<uint64_t>(m_nodelist.size());
	if((world.nodes = (Point_t *)malloc(sizeof(Point_t) * world.info.node.count)) == nullptr)
	{
		return;
	}
	memset(world.nodes, 0x00, sizeof(Point_t) * world.info.node.count);
#else
	world.node_count = static_cast<uint64_t>(m_nodelist.size());
	if((world.nodes = (Point_t *)malloc(sizeof(Point_t) * world.node_count)) == nullptr)
	{
		return;
	}
	memset(world.nodes, 0x00, sizeof(Point_t) * world.node_count);
#endif
	index = 0;
	for (auto i = m_nodelist.cbegin(), end = m_nodelist.cend(); i != end; ++i)
	{
		Point_t node = i.value();
		world.nodes[index].id = node.id;
		world.nodes[index].x = node.x;
		world.nodes[index].y = node.y;
		index++;
	}

	TR_INF << "nodes:" << m_nodelist.size() << "ways:" << m_waylist.size();
}

void TrImportOsmStream::setNodeIds(World_t & world)
{
	if(world.nodes == nullptr)
	{
		TR_WRN << "nodes == nullptr";
		return;
	}
	int index = 0;
	for (auto i = m_nodelist.cbegin(), end = m_nodelist.cend(); i != end; ++i)
	{
		world.nodes[index].id = i.key();
		index++;
	}
}

void TrImportOsmStream::addRelation(const Relation & rel)
{
	Rel_t crel;
	crel.flags = rel.m_flags;
	crel.r_count = static_cast<uint>(rel.m_members.size());
	crel.id = rel.m_id;

	if((crel.members = (RelMember_t *)malloc(sizeof(RelMember_t) * crel.r_count)) == nullptr)
		return;
	for(size_t i = 0; i<crel.r_count; i++)
	{
		crel.members[i] = rel.m_members[i];
	}
	m_rellist.append(crel);
}

uint64_t TrImportOsmStream::getClass(const QString & value)
{
	uint64_t ret = 0;

	if(value == "service")
		return 0x0000000000000009;
	if(value == "escape")
		return 0x0000000000000009;
	if(value == "bus_guideway")
		return 0x0000000000000009;

	if(value == "track")
		return 0x000000000000000A;

	if(value == "path")
		return 0x000000000000000B;
	if(value == "bridleway")
		return 0x000000000000000B;
	if(value == "footway")
		return 0x000000000000000F;
	if(value == "corridor")
		return 0x000000000000000F;

	if(value == "cycleway")
		return 0x000000000000000C;
	if(value == "steps")
		return 0x000000000000000D;
	if(value == "via_ferrata")
		return 0x000000000000000D;

	// TODO: check field vs. highway; -> check: k='area' v='yes' /> 
	//if(value == "pedestrian")
	//	return 0x0000000000000000;
		//return FLAG_FEATURE_AERA | FIELD_SCHOOL | TYPE_NATURAL;
		//return 0x000000000000000E;

	if(value.endsWith("_link"))
	{
		ret |= FLAG_RAMP;
	}
	if(value.startsWith("motorway"))
		return (ret | 0x0000000000000001);

	if(value.startsWith("trunk"))
		return (ret | 0x0000000000000002);

	if(value.startsWith("primary"))
		return (ret | 0x0000000000000003);

	if(value.startsWith("secondary"))
		return (ret | 0x0000000000000004);

	if(value.startsWith("tertiary"))
		return (ret | 0x0000000000000005);

	if(value.startsWith("unclassified"))
		return (ret | 0x0000000000000006);

	if(value.startsWith("residential"))
		return (ret | 0x0000000000000007);

	if(value.startsWith("living_street"))
		return (ret | 0x0000000000000008);

	return 0;
}

uint64_t TrImportOsmStream::getDir(const QString & value)
{
	if(value == "1")
		return(1);

	if(value == "true")
		return(1);

	if(value == "yes")
		return(1);

	if(value == "-1")
		return(0);
	// TODO: should be '2', workaround because negative onways
	// are not working - no oneway -> both directions!

	if(value == "roundabout")
		return(1);

	if(value == "mini_roundabout")
		return(1);

	return(0);              // both directions
}

uint64_t TrImportOsmStream::getLanes()
{
	uint64_t ret = 0;
	uint64_t lane = 0;
	bool ok = false;

	if(m_tags.contains("lanes"))
	{
		lane = m_tags["lanes"].toULongLong(&ok);
		if(ok)
			ret |= (lane & 0x0000000000000007);
		//m_id = attributes.value("id").toULongLong(&ok);
	}
	if(m_tags.contains("lanes:forward"))
	{
		lane = m_tags["lanes:forward"].toULongLong(&ok);
		if(ok)
			ret |= (lane << 16);
	}
	if(m_tags.contains("lanes:backward"))
	{
		lane = m_tags["lanes:backward"].toULongLong(&ok);
		if(ok)
			ret |= (lane << 24);
	}
	// TODO:
	//"lanes:bus"
	//"lanes:psv"
	//"lanes:taxi"
	//"lanes:hov"

	// TODO: turn-lane etc.

	return ret;
}

// v='right_of:1'
uint64_t TrImportOsmStream::getPlacement(const QString & value)
{
	uint64_t ret = 0L;
	QStringList plist = value.split(':');
	if(plist.size() != 2)
		return 0;
	if(plist[0] == "right_of")
		ret |= 0x01;
	if(plist[0] == "left_of")
		ret |= 0x02;
	if(plist[0] == "middle_of")
		ret |= 0x04;
	uint8_t count = static_cast<uint8_t>(plist[1].toInt());
	ret |= (count << 4);
	// TODO: Placement?
	return ret;
}


bool TrImportOsmStream::parkingMode(const QString & part, uint64_t & code)
{
	if(part == "both")
	{
		code |= PARK_CODE_R; //0x0000000000000001;
		code |= PARK_CODE_L; //0x0000000100000000;
		return true;
	}
	if(part == "left")
	{
		code |= PARK_CODE_L;
		return true;
	}
	if(part == "right")
	{
		code |= PARK_CODE_R;
		return true;
	}
	return false;
}

uint64_t TrImportOsmStream::parkingRes(const QString & value, uint64_t & code)
{
	uint64_t ret = 0;
	uint64_t mode = 0;

	if(value == "no")
	{
		mode |= V_PARK_NO;
	}
	if(value == "no_parking")
	{
		mode |= V_PARK_NO;
	}
	if(value == "no_stopping")
	{
		mode |= V_PARK_NO_STOP;
	}
	if(code & PARK_CODE_L)
	{
		ret |= (mode << 32);
	}
	if(code & PARK_CODE_R)
	{
		ret |= mode;
	}
	return ret;
}

uint64_t TrImportOsmStream::parkingOrientation(const QString & value, uint64_t & code)
{
	uint64_t mode = 0;
	uint64_t ret = 0;

	if(value == "parallel")
	{
		mode |= V_PARK_PARALLEL;
	}
	if(value == "diagonal")
	{
		mode |= V_PARK_DIAGONAL;
	}
	if(value == "perpendicular")
	{
		mode |= V_PARK_PERPENDI;
	}
	if(code & PARK_CODE_L)
	{
		ret |= (mode << 32);
	}
	if(code & PARK_CODE_R)
	{
		ret |= mode;
	}

	/*if(!ret)
		return ret;
	if(code & 0x0000000000000001)
		ret |= FLAG_PARKING_R;
	if(code & 0x0000000100000000)
		ret |= FLAG_PARKING_L;*/
	return ret;
}


// act_way->parking = (world->way_parking >> 20);
// exp: <tag k='parking:left:orientation' v='parallel' />

// TODO: parking:left lane
// parking:left:orientation

uint64_t TrImportOsmStream::getParking()
{
	QMapIterator<QString, QString> i(m_tags);
	uint64_t ret = 0;
	uint64_t mode = 0;

	while (i.hasNext())
	{
		i.next();
		if(i.key().startsWith("parking"))
		{
			QStringList plist = i.key().split(':');
			if(plist.size() > 1)
			{
				mode = 0;
				if(parkingMode(plist[1], mode))
				{
					ret |= mode;
					if(plist.size() > 2)
					{
						if(plist[2] == "restriction")
						{
							ret |= parkingRes(i.value(), mode);
							ret |= mode;
						}
						if(plist[2] == "orientation")
						{
							ret |= parkingOrientation(i.value(), mode);
							ret |= mode;
							//TR_INF << "oooo> " << HEX << mode;
						}
					}
					else
					{
						// "no", "no_parking", "no_stopping"
						if(i.value().startsWith("no"))
						{
							if(mode & PARK_CODE_R)
								ret |= V_PARK_NO;
							if(mode & PARK_CODE_L)
								ret |= (static_cast<uint64_t>(V_PARK_NO) << 32);
						}
						if(i.value() == "separate")
						{
							if(mode & PARK_CODE_R)
								ret |= V_PARK_SEPARATE;
							if(mode & PARK_CODE_L)
								ret |= (static_cast<uint64_t>(V_PARK_SEPARATE) << 32);
						}
					}
				}
				else
				{
				}
			}
		}
	}
	return ret;
}


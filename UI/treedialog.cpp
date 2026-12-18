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

#include <QFile>
#include <QFileDialog>
#include <QMessageBox>
#include <tr_geo_object.h>

#include "treedialog.h"
#include "qevent.h"
#include "ui_treedialog.h"


TreeElement::TreeElement()
	: flur_nr("")
	, pic_nr("")
	, road{""}
	, etc{""}

	, act(0)
	, osm_id(0)
	, osm_inc(0)
	, coor_x(0.0)
	, coor_y(0.0)
	, scan("")

	, tree_type("")
	, height(0)
	, single(0)
	, age(0)
	, dia(0)
	, stem_count(0)
	, dia_min(0)
	, dia_max(0)

	, rel_flags(0x0000000000000000)
	, rel_other("")

	, cond_flags(0x0000000000000000)
	, root_other("")
	, stem_other("")
	, crown_limit("")
	, crown_other("")

	, all()
	, user_nr(1)
	, date(1994, 9, 1)
	, user_name("")
{
}

TreeDialog::TreeDialog(QWidget *parent)
	: QDialog(parent)
	, ui(new Ui::TreeDialog)
	, m_ok_clicked(false)
	, m_mode(0)
	, m_path(".")
	, m_view_scan(nullptr)
{
	ui->setupUi(this);

	ui->treeWidget->setColumnCount(1);
	ui->treeWidget->setHeaderLabel("Blatt und Baumnr.");
	this->setWindowTitle("Trees (unloaded)");
}

TreeDialog::~TreeDialog()
{
	delete ui;
}

void TreeDialog::save(const QString &fname)
{
	QFile file(fname);
	if (!file.open(QIODevice::WriteOnly | QIODevice::Text))
		return;

	if(fname.endsWith(".csv"))
	{
		QTextStream out(&file);
		out << "map, " << "local_id, " << "flur_nr, " << "pic_nr, " << "street, " << "etc, ";
		out << "act, " << "inc, " << "osm_id, " << "x, " << "y, " << "scan, ";
		out << "type, " << "height," << "single," << "age, ";
		out << "dia, " << "count," << "dia_max," << "dia_min, ";
		out << "re_root_1, " << "re_root_2," << "re_root_3, " << "re_root_4, ";
		out << "re_root_5, " << "re_root_6," << "re_root_7, " << "re_root_8, ";
		out << "re_plant_1, " << "re_plant_2," << "re_plant_3, " << "rel_etc, ";
		out << "cond_root_1, " << "cond_root_2," << "cond_root_3, " << "cond_root_4," << "cond_etc, ";
		out << "cond_stem_1, " << "cond_stem_2," << "cond_stem_3, " << "cond_stem_4,";
		out << "cond_stem_5, " << "cond_stem_6," << "cond_stem_7, " << "cond_stem_8," << "cond_stem, ";
		out << "cond_crown_1, " << "cond_crown_2," << "cond_crown_3, " << "cond_crown_4,";
		out << "cond_crown_5, " << "cond_crown_6," << "cond_crown_7, " << "cond_limit, ";
		out << "cond_crown, " << "ALL, " << "nr, " << "date, " << "user";
		out << "\n";

		for (auto i = m_tree_map.cbegin(), end = m_tree_map.cend(); i != end; ++i)
		{
			QMap<int, TreeElement> nr_map = i.value();
			for (auto j = nr_map.cbegin(), end = nr_map.cend(); j != end; ++j)
			{
				TreeElement * elem = getTreeNodeData(i.key(), QString::number(j.key()));
				if(elem == nullptr)
					return;
				out << i.key() << ", " << j.key();
				saveTreeCsv(out, *elem);
				out << "\n";
			}
		}
		return;
	}

	QXmlStreamWriter out(&file);
	out.setAutoFormatting(true);
	out.writeStartDocument();

	out.writeStartElement(TREE_LIST);
	for (auto i = m_tree_map.cbegin(), end = m_tree_map.cend(); i != end; ++i)
	{
		QMap<int, TreeElement> nr_map = i.value();
		for (auto j = nr_map.cbegin(), end = nr_map.cend(); j != end; ++j)
		{
			out.writeStartElement(TREE);
			out.writeAttribute("map", i.key());
			out.writeAttribute("local_id", QString::number(j.key()));
			TreeElement * elem = getTreeNodeData(i.key(), QString::number(j.key()));
			if(elem == nullptr)
				return;
			createXmlPair(out, BUND_POS_MAP, i.key());
			createXmlInt(out, BUND_POS_TREE_NR, j.key());
			saveTree(out, *elem);
			out.writeEndElement();
		}
	}
	out.writeEndElement();
}

void TreeDialog::elementToGui(const TreeElement & te)
{
	ui->flurNr->setText(te.flur_nr);
	ui->picNr->setText(te.pic_nr);
	ui->road->setText(te.road);
	ui->etc->setText(te.etc);

	ui->act->setCurrentIndex(te.act);
	if(te.osm_inc == 0)
		ui->inOSM->setCheckState(Qt::Unchecked);
	else
		ui->inOSM->setCheckState(Qt::Checked);
	ui->OSM_ID->setText(QString::number(te.osm_id, 10));
	ui->CoorX->setText(QString::number(te.coor_x, 'g', 10));
	ui->CoorY->setText(QString::number(te.coor_y, 'g', 10));
	ui->scan_fname->setText(te.scan);

	ui->type->setText(te.tree_type);
	ui->treeHeight->setCurrentIndex(te.height);
	if(te.single == 0)
		ui->singleTree->setCheckState(Qt::Unchecked);
	else
		ui->singleTree->setCheckState(Qt::Checked);
	ui->age->setValue(te.age);
	ui->diameter->setValue(te.dia);
	ui->trunkCount->setValue(te.stem_count);
	ui->diameterMin->setValue(te.dia_min);
	ui->diameterMax->setValue(te.dia_max);

	relFlagsToGui(te.rel_flags);
	ui->rel_misc->setText(te.rel_other);
	condFlagsToGui(te.cond_flags);
	ui->cond_roor_misc->setText(te.root_other);
	ui->cond_stem_misc->setText(te.stem_other);
	ui->cond_crown_misc->setText(te.crown_other);
	ui->cond_limit->setText(te.crown_limit);

	ui->impression->setCurrentIndex(te.all);
	ui->user_nr->setValue(te.user_nr);
	ui->dateEdit->setDate(te.date);
	ui->user_name->setText(te.user_name);
}

void TreeDialog::guiToElement(TreeElement & te)
{
	te.flur_nr = ui->flurNr->text();
	te.pic_nr = ui->picNr->text();
	te.road = ui->road->text();
	te.etc = ui->etc->text();

	te.act = ui->act->currentIndex();
	te.osm_inc = ui->inOSM->checkState();
	te.osm_id = getID(ui->OSM_ID->text());
	te.coor_x = getCoor(ui->CoorX->text());
	te.coor_y = getCoor(ui->CoorY->text());
	te.scan = ui->scan_fname->text();

	te.tree_type = ui->type->text();
	te.height = ui->treeHeight->currentIndex();
	te.single = ui->singleTree->checkState();
	te.age = ui->age->value();
	te.dia = ui->diameter->value();
	te.stem_count = ui->trunkCount->value();
	te.dia_min = ui->diameterMin->value();
	te.dia_max = ui->diameterMax->value();

	te.rel_flags = relFlags();
	te.rel_other = ui->rel_misc->text();
	te.cond_flags = condFlags();
	te.root_other = ui->cond_roor_misc->text();
	te.stem_other = ui->cond_stem_misc->text();
	te.crown_other = ui->cond_crown_misc->text();
	te.crown_limit = ui->cond_limit->text();

	te.all = ui->impression->currentIndex();
	te.user_nr = ui->user_nr->value();
	te.date = ui->dateEdit->date();
	te.user_name = ui->user_name->text();
}

void TreeDialog::guiToTreelist(const QString &base, int id)
{
	guiToElement(m_tree_map[base][id]);
}

void TreeDialog::saveTree(QXmlStreamWriter &out, const TreeElement & te)
{
	createXmlPair(out, BUND_POS_FLUR, te.flur_nr);
	createXmlPair(out, BUND_POS_PIC_NR, te.pic_nr);
	createXmlPair(out, BUND_POS_ROAD, te.road);
	createXmlPair(out, BUND_POS_ETC, te.etc);
	createXmlInt(out, BUND_POS_ACT, te.act);
	createXmlInt(out, BUND_POS_OSM_INC, te.osm_inc);
	createXmlInt(out, BUND_POS_OSM_ID, te.osm_id);

	createXmlDouble(out, BUND_POS_COOR_X, te.coor_x);
	createXmlDouble(out, BUND_POS_COOR_Y, te.coor_y);
	createXmlPair(out, BUND_POS_SCAN, te.scan);

	createXmlPair(out, BUND_DESC_TYPE, te.tree_type);
	createXmlInt(out, BUND_DESC_HEIGHT, te.height);
	createXmlInt(out, BUND_DESC_SINGLE, te.single);
	createXmlInt(out, BUND_DESC_AGE, te.age);
	createXmlDouble(out, BUND_DESC_DIA, te.dia);
	createXmlInt(out, BUND_DESC_COUNT, te.stem_count);
	createXmlDouble(out, BUND_DESC_DIA_MIN, te.dia_min);
	createXmlDouble(out, BUND_DESC_DIA_MAX, te.dia_max);

	QString rel_flags = "0x" + QString::number(te.rel_flags, 16);
	createXmlPair(out, BUND_REL_FLAGS, rel_flags);
	createXmlPair(out, BUND_REL_OTHER, te.rel_other);

	QString cond_flags = "0x" + QString::number(te.cond_flags, 16);
	createXmlPair(out, BUND_COND_FLAGS, cond_flags);
	createXmlPair(out, BUND_COND_ROOT_OTHER, te.root_other);
	createXmlPair(out, BUND_COND_STEM_OTHER, te.stem_other);
	createXmlPair(out, BUND_COND_CROWN_OTHER, te.crown_other);
	createXmlPair(out, BUND_COND_CROWN_LIMIT, te.crown_limit);

	createXmlInt(out, BUND_ALL, te.all);
	createXmlInt(out, BUND_ALL_USER_NR, te.user_nr);
	//QString all_date = te.date.toString(Qt::ISODate);
	QString all_date = te.date.toString("dd.MM.yyyy");
	createXmlPair(out, BUND_ALL_USER_DATE, all_date);
	createXmlPair(out, BUND_ALL_USER_NAME, te.user_name);
}

void TreeDialog::saveTreeCsv(QTextStream &out, const TreeElement &te)
{
	out << ", " << te.flur_nr << ", " << te.pic_nr;
	out << ", " << te.road <<  ", " << te.etc;
	out << ", " << te.act << ", " << te.osm_inc << ", " << te.osm_id;
	out << ", " << QString::number(te.coor_x, 'g', 10);
	out << ", " << QString::number(te.coor_y, 'g', 10);
	out << ", " << te.scan;

	out << ", " << te.tree_type << ", " << te.height;
	// TODO: list index to string?
	out << ", " << te.single << ", " << te.age;
	out << ", " << te.dia << ", " << te.stem_count;
	out << ", " << te.dia_max << ", " << te.dia_min;

	out << ", " << getBitValue(te.rel_flags, BUND_REL_ROOT_1);
	out << ", " << getBitValue(te.rel_flags, BUND_REL_ROOT_2);
	out << ", " << getBitValue(te.rel_flags, BUND_REL_ROOT_3);
	out << ", " << getBitValue(te.rel_flags, BUND_REL_ROOT_4);
	out << ", " << getBitValue(te.rel_flags, BUND_REL_ROOT_5);
	out << ", " << getBitValue(te.rel_flags, BUND_REL_ROOT_6);
	out << ", " << getBitValue(te.rel_flags, BUND_REL_ROOT_7);
	out << ", " << getBitValue(te.rel_flags, BUND_REL_ROOT_8);

	out << ", " << getBitValue(te.rel_flags, BUND_REL_PLANT_1);
	out << ", " << getBitValue(te.rel_flags, BUND_REL_PLANT_2);
	out << ", " << getBitValue(te.rel_flags, BUND_REL_PLANT_3);
	out << ", " << te.rel_other;

	out << ", " << getBitValue(te.cond_flags, BUND_COND_ROOT_1);
	out << ", " << getBitValue(te.cond_flags, BUND_COND_ROOT_2);
	out << ", " << getBitValue(te.cond_flags, BUND_COND_ROOT_3);
	out << ", " << getBitValue(te.cond_flags, BUND_COND_ROOT_4);
	out << ", " << te.root_other;

	out << ", " << getBitValue(te.cond_flags, BUND_COND_STEM_1);
	out << ", " << getBitValue(te.cond_flags, BUND_COND_STEM_2);
	out << ", " << getBitValue(te.cond_flags, BUND_COND_STEM_3);
	out << ", " << getBitValue(te.cond_flags, BUND_COND_STEM_4);
	out << ", " << getBitValue(te.cond_flags, BUND_COND_STEM_5);
	out << ", " << getBitValue(te.cond_flags, BUND_COND_STEM_6);
	out << ", " << getBitValue(te.cond_flags, BUND_COND_STEM_7);
	out << ", " << getBitValue(te.cond_flags, BUND_COND_STEM_8);
	out << ", " << te.stem_other;

	out << ", " << getBitValue(te.cond_flags, BUND_COND_CROWN_1);
	out << ", " << getBitValue(te.cond_flags, BUND_COND_CROWN_2);
	out << ", " << getBitValue(te.cond_flags, BUND_COND_CROWN_3);
	out << ", " << getBitValue(te.cond_flags, BUND_COND_CROWN_4);
	out << ", " << getBitValue(te.cond_flags, BUND_COND_CROWN_5);
	out << ", " << getBitValue(te.cond_flags, BUND_COND_CROWN_6);
	out << ", " << getBitValue(te.cond_flags, BUND_COND_CROWN_7);
	out << ", " << te.crown_limit;
	out << ", " << te.crown_other;
	out << ", " << te.all;
	out << ", " << te.user_nr;
	out << ", " << te.date.toString(Qt::TextDate); //(Qt::ISODate);
	out << ", " << te.user_name;
}

bool TreeDialog::getBitValue(uint64_t val, uint64_t mask)
{
	return ((val & mask) == mask);
}

QTreeWidgetItem * TreeDialog::getTreeItem(QTreeWidgetItem * base, const QString &node)
{
	int childCount = base->childCount();
	for (int i = 0; i < childCount; ++i)
	{
		QTreeWidgetItem *child = base->child(i);
		QString test = child->data(0, Qt::DisplayRole).toString();
		if(test == node)
			return child;
	}
	return nullptr;
}

QTreeWidgetItem * TreeDialog::getBaseTreeItem(QTreeWidgetItem * base, const QString &node)
{
	QList<QTreeWidgetItem *> ilist = ui->treeWidget->findItems(node, Qt::MatchExactly);
	if(ilist.size() == 1)
	{
		if(ilist.size() == 1)
			return ilist[0];
	}
	return nullptr;
}

void TreeDialog::keyPressEvent(QKeyEvent *event)
{
	if(Qt::Key_Return == event->key())
		TR_INF << "enter:" << event->key();
}

bool TreeDialog::hasTreeItem(const QString &page, int id)
{
	if(m_tree_map.contains(page))
	{
		if(m_tree_map[page].contains(id))
			return true;
	}
	return false;
}

void TreeDialog::addTreeNodeData(const QString &page, const QString &nr)
{
	TreeElement tree_element;
	int index = getID(nr);

	if(m_tree_map.contains(page))
	{
		m_tree_map[page][index] = tree_element;
	}
	else
	{
		QMap<int, TreeElement> tree;
		tree[index] = tree_element;
		m_tree_map[page] = tree;
	}
}

bool TreeDialog::setScanFileName(const QString &page, const QString &nr)
{
	QStringList maplist_1 = page.split('/');

	if(maplist_1.size() != 2)
		return false;
	QStringList maplist_2 = maplist_1[0].split('.');
	if(maplist_2.size() != 5)
		return false;

	QString fname = maplist_2[0] + maplist_2[1] + maplist_2[2] + "_" + maplist_2[3] +
			"_" + maplist_2[4] + "_" + maplist_1[1] + "-" + nr + ".jpg";
	QFile file(m_path.absolutePath() + "/" + fname);
	if(file.exists())
	{
		ui->scan_fname->setText(fname);
		return true;
	}
	return false;
}

TreeElement * TreeDialog::getTreeNodeData(const QString &page, const QString &nr)
{
	if(page == "")
		return nullptr;
	int index = getID(nr);
	if(m_tree_map.contains(page))
	{
		if(m_tree_map[page].contains(index))
			return &(m_tree_map[page][index]);
	}
	QMap<int, TreeElement> tree = m_tree_map[page];
	if(index == 0)
		return nullptr;
	if(hasTreeItem(page, index))
		return &(m_tree_map[page][index]);
	return nullptr;
}


void TreeDialog::setTreeNode(const QString &page, const QString &nr)
{
	ui->treeWidget->clearSelection();

	if(m_tree_map.contains(page))
	{
		QTreeWidgetItem * imap = getBaseTreeItem(ui->treeWidget->topLevelItem(0), page);
		if(imap != nullptr)
		{
			QTreeWidgetItem * inr = getTreeItem(imap, nr);
			if(inr != nullptr)
			{
				inr->setSelected(true);
			}
		}
	}
}

void TreeDialog::resetTreeItems()
{
	ui->treeWidget->clear();
	for (auto i = m_tree_map.cbegin(), end = m_tree_map.cend(); i != end; ++i)
	{
		QMap<int, TreeElement> nr_map = i.value();
		QStringList list;
		list.append(i.key());
		QTreeWidgetItem *jmap = new QTreeWidgetItem(ui->treeWidget, list, Qt::DisplayRole);
		for (auto j = nr_map.cbegin(), end = nr_map.cend(); j != end; ++j)
		{
			QTreeWidgetItem *jnr = addTreeNodeItem(jmap, QString::number(j.key()));
			jnr->setExpanded(true);
		}
		jmap->setExpanded(true);
	}
}


QTreeWidgetItem * TreeDialog::addTreeNodeItem(QTreeWidgetItem * parent, const QString &item_name)
{
	QStringList list;
	list.append(item_name);
	QTreeWidgetItem *item = new QTreeWidgetItem(parent, list, Qt::DisplayRole);
	return item;
}

void TreeDialog::addTreeNode(const QString &page, const QString &nr)
{
	ui->treeWidget->clearSelection();
	//ui->treeWidget->setSelectionModel();

	if(m_tree_map.contains(page))
	{
		QTreeWidgetItem * imap = getBaseTreeItem(ui->treeWidget->topLevelItem(0), page);
		if(imap != nullptr)
		{
			QTreeWidgetItem * inr = getTreeItem(imap, nr);
			if(inr == nullptr)
			{
				QTreeWidgetItem *jnr = addTreeNodeItem(imap, nr);
				jnr->setSelected(true);
				imap->setExpanded(true);

				addTreeNodeData(page, nr);
			}
			else
			{
				inr->setSelected(true);
			}
		}
		return;
	}
	QStringList list;
	list.append(page);
	QTreeWidgetItem *jmap = new QTreeWidgetItem(ui->treeWidget, list, Qt::DisplayRole);
	QTreeWidgetItem *inr = addTreeNodeItem(jmap, nr);
	inr->setSelected(true);
	jmap->setExpanded(true);

	addTreeNodeData(page, nr);

	ui->map->setText(page);
	ui->treeNr->setValue(getID(nr));
}


void TreeDialog::read(const QString &fname)
{
	QFile file(fname);
	if(!file.exists())
	{
		if (!file.open(QIODevice::WriteOnly | QIODevice::Text))
		{
			return;
		}
	}
	if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
	{
		return;
	}
	QXmlStreamReader xml;
	xml.setDevice(&file);

	QString local_map;
	QString local_nr;
	int local_id = 0;
	//TreeElement * element = nullptr;

	while (!xml.atEnd())
	{
		xml.readNext();
		if(xml.isStartElement())
		{
			if(xml.name().toString() == TREE_LIST)
			{
			}
			if(xml.name().toString() == TREE)
			{
				QXmlStreamAttributes attrs = xml.attributes();
				//QString ref = attrs.value("map").toString() + "_" +
				//		attrs.value("local_id").toString();
				if(attrs.value("map").toString() != "")
				{
					local_map = attrs.value("map").toString();
					local_nr = attrs.value("local_id").toString();
					local_id = getID(local_nr);
					addTreeNode(local_map, local_nr);
				}
			}
			if(xml.name().toString() == TAG)
			{
				QXmlStreamAttributes attrs = xml.attributes();
				QString key = attrs.value("k").toString();
				QString value = attrs.value("v").toString();

				if(key == BUND_POS_MAP)
				{
					ui->map->setText(value);
				}
				if(key == BUND_POS_TREE_NR)
				{
					ui->treeNr->setValue(getID(value));
				}
				if(key == BUND_POS_FLUR)
				{
					m_tree_map[local_map][local_id].flur_nr = value;
				}
				if(key == BUND_POS_PIC_NR)
				{
					m_tree_map[local_map][local_id].pic_nr = value;
				}
				if(key == BUND_POS_ROAD)
				{
					m_tree_map[local_map][local_id].road = value;
					//ui->road->setText(value);
				}
				if(key == BUND_POS_ETC)
				{
					m_tree_map[local_map][local_id].etc = value;
				}
				if(key == BUND_POS_ACT)
				{
					//ui->act->setCurrentIndex(getID(value));
					m_tree_map[local_map][local_id].act = getID(value);
				}
				if(key == BUND_POS_OSM_INC)
				{
					m_tree_map[local_map][local_id].osm_inc = getID(value);
				}
				if(key == BUND_POS_OSM_ID)
				{
					//ui->OSM_ID->setText(value);
					m_tree_map[local_map][local_id].osm_id = getID(value);
				}

				if(key == BUND_POS_COOR_X)
				{
					m_tree_map[local_map][local_id].coor_x = getCoor(value);
				}
				if(key == BUND_POS_COOR_Y)
				{
					m_tree_map[local_map][local_id].coor_y = getCoor(value);
				}
				if(key == BUND_POS_SCAN)
				{
					m_tree_map[local_map][local_id].scan = value;
				}
				if(key == BUND_DESC_TYPE)
				{
					m_tree_map[local_map][local_id].tree_type = value;
					//ui->type->setText(value);
				}
				if(key == BUND_DESC_HEIGHT)
				{
					m_tree_map[local_map][local_id].height = getCoor(value);
					//ui->treeHeight->setCurrentIndex(getID(value));
				}
				if(key == BUND_DESC_SINGLE)
				{
					m_tree_map[local_map][local_id].single = getID(value);
					//ui->singleTree->setCheckState(getCheckState(value));
				}
				if(key == BUND_DESC_AGE)
				{
					m_tree_map[local_map][local_id].age = getID(value);
					//ui->age->setValue(getID(value));
				}
				if(key == BUND_DESC_DIA)
				{
					m_tree_map[local_map][local_id].dia = getCoor(value);
					//ui->diameter->setValue(getID(value));
				}
				if(key == BUND_DESC_COUNT)
				{
					m_tree_map[local_map][local_id].stem_count = getID(value);
					//ui->trunkCount->setValue(getID(value));
				}
				if(key == BUND_DESC_DIA_MIN)
				{
					m_tree_map[local_map][local_id].dia_min = getCoor(value);
					//ui->diameterMin->setValue(getID(value));
				}
				if(key == BUND_DESC_DIA_MAX)
				{
					m_tree_map[local_map][local_id].dia_max = getCoor(value);
					//ui->diameterMax->setValue(getID(value));
				}

				if(key == BUND_REL_FLAGS)
				{
					uint64_t flags = getFlags(value);
					m_tree_map[local_map][local_id].rel_flags = flags;
				}
				if(key == BUND_REL_OTHER)
				{
					m_tree_map[local_map][local_id].rel_other = value;
				}
				if(key == BUND_COND_FLAGS)
				{
					uint64_t flags = getFlags(value);
					m_tree_map[local_map][local_id].cond_flags = flags;
				}
				if(key == BUND_COND_ROOT_OTHER)
				{
					m_tree_map[local_map][local_id].root_other = value;
				}
				if(key == BUND_COND_STEM_OTHER)
				{
					m_tree_map[local_map][local_id].stem_other = value;
				}
				if(key == BUND_COND_CROWN_OTHER)
				{
					m_tree_map[local_map][local_id].crown_other = value;
				}
				if(key == BUND_COND_CROWN_LIMIT)
				{
					m_tree_map[local_map][local_id].crown_limit = value;
				}
				if(key == BUND_ALL)
				{
					m_tree_map[local_map][local_id].all = getID(value);
				}
				if(key == BUND_ALL_USER_NR)
				{
					m_tree_map[local_map][local_id].user_nr = getID(value);
				}
				if(key == BUND_ALL_USER_DATE)
				{
					if(value.size() < 10)
					{
						m_tree_map[local_map][local_id].date.setDate(1996, 1, 23);
					}
					else
					{
						int day = value.mid(0,2).toInt();
						int month = value.mid(3,2).toInt();
						int year = value.mid(6,4).toInt();
						m_tree_map[local_map][local_id].date.setDate(year, month, day);
					}
				}
				if(key == BUND_ALL_USER_NAME)
				{
					m_tree_map[local_map][local_id].user_name = value;
				}
				//TR_INF << key << value;
			}
		}
		if(xml.isEndElement())
		{
			if(xml.name().toString() == TREE_LIST)
			{
			}
			if(xml.name().toString() == TREE)
			{
				//int index = getID(local_nr);
				local_map = "";
				local_nr = "";
				local_id = 0;
				//element = nullptr;
			}
		}
	}
	if (xml.hasError())
	{
		//... do error handling
	}
}

bool TreeDialog::setBaseFromString(QString &name, QString &tree_id)
{
	QStringList list = name.split(u' ');
	//bool ret = false;
	if(list.size() >= 3)
	{
		if(list[0] == "ott")
		{
			name = list[1];
			tree_id = list[2];
			ui->inOSM->setCheckState(Qt::Unchecked);
			return true;
		}
	}

	QMessageBox msgBox(this);
	QString msg = "  Add: 'ott " + ui->map->text() + " " + ui->treeNr->text() + "'?  ";
	msgBox.setText(msg);
	msgBox.setStandardButtons(QMessageBox::Ok | QMessageBox::Cancel);
	msgBox.setDefaultButton(QMessageBox::Ok);
	int ret = msgBox.exec();
	if(ret == QMessageBox::Cancel)
	{
		return false;
	}

	name = ui->map->text();
	tree_id = ui->treeNr->text();
	ui->inOSM->setCheckState(Qt::Checked);
	return true;
}

void TreeDialog::setNodeData(const QString &name, const QString &osm_id,
							 const QString &x, const QString &y, const QString &data)
{
	QString msg = name;

	QString tree_id;
	if(!setBaseFromString(msg, tree_id))
		return;

	int poi_data = getID(data);
	poi_data &= 0x000000000000ffff;

	ui->tree_tab->setCurrentIndex(0);

	int t_id = getID(tree_id);
	ui->map->setText(msg);
	ui->treeNr->setValue(t_id);

	if(t_id == 0)
		return;
	if(hasTreeItem(msg, t_id))
	{
		TreeElement * elem = getTreeNodeData(msg, tree_id);
		if(elem != nullptr)
		{
			elementToGui(*elem);
			setTreeNode(msg, tree_id);
		}
	}
	else
	{
		TreeElement tree;
		elementToGui(tree);
		addTreeNode(msg, tree_id);
	}
	this->setScanFileName(ui->map->text(), tree_id);

	//else
	//	ui->map->setText(name);
	//if(hasTreeItem(, ))
	//ui->inOSM->setCheckState(osm);
	ui->OSM_ID->setText(osm_id);
	ui->CoorX->setText(x);
	ui->CoorY->setText(y);
	if(poi_data)
		ui->diameterMax->setValue(poi_data/10.0);
	if(getTreeNodeData(ui->map->text(), ui->treeNr->text()) == nullptr)
			return;
	m_tree_map[ui->map->text()][t_id].osm_id = getCoor(ui->OSM_ID->text());
	m_tree_map[ui->map->text()][t_id].coor_x = getCoor(ui->CoorX->text());
	m_tree_map[ui->map->text()][t_id].coor_y = getCoor(ui->CoorY->text());

	m_mode = 1;
}

/*void TreeDialog::setCoorData(const QString &x, const QString &y)
{
	ui->CoorX->setText(x);
	ui->CoorY->setText(y);
}*/

void TreeDialog::on_treeSelect_activated(int index)
{
	QString select = ui->treeSelect->currentText();
	ui->type->setText(select);
}

void TreeDialog::createXmlPair(QXmlStreamWriter &out, const QString &name, const QString &value)
{
	out.writeStartElement(TAG);
	out.writeAttribute("k", name);
	out.writeAttribute("v", value);
	out.writeEndElement();
}

void TreeDialog::createXmlInt(QXmlStreamWriter &out, const QString &name, int64_t value)
{
	createXmlPair(out, name, QString::number(value));
}

void TreeDialog::createXmlDouble(QXmlStreamWriter &out, const QString &name, double value)
{
	createXmlPair(out, name, QString::number(value, 'g', 10));
}

uint64_t TreeDialog::relFlags()
{
	uint64_t flags = 0x0000000000000000;

	if(ui->rel_roots_1->isChecked())
		flags |= BUND_REL_ROOT_1;
	if(ui->rel_roots_2->isChecked())
		flags |= BUND_REL_ROOT_2;
	if(ui->rel_roots_3->isChecked())
		flags |= BUND_REL_ROOT_3;
	if(ui->rel_roots_4->isChecked())
		flags |= BUND_REL_ROOT_4;
	if(ui->rel_roots_5->isChecked())
		flags |= BUND_REL_ROOT_5;
	if(ui->rel_roots_6->isChecked())
		flags |= BUND_REL_ROOT_6;
	if(ui->rel_roots_7->isChecked())
		flags |= BUND_REL_ROOT_7;
	if(ui->rel_roots_8->isChecked())
		flags |= BUND_REL_ROOT_8;
	if(ui->rel_planting_1->isChecked())
		flags |= BUND_REL_PLANT_1;
	if(ui->rel_planting_2->isChecked())
		flags |= BUND_REL_PLANT_2;
	if(ui->rel_planting_3->isChecked())
		flags |= BUND_REL_PLANT_3;
	return flags;
}

void TreeDialog::relFlagsToGui(uint64_t flags)
{
	if(flags & BUND_REL_ROOT_1)
		ui->rel_roots_1->setCheckState(Qt::Checked);
	else
		ui->rel_roots_1->setCheckState(Qt::Unchecked);
	if(flags & BUND_REL_ROOT_2)
		ui->rel_roots_2->setCheckState(Qt::Checked);
	else
		ui->rel_roots_2->setCheckState(Qt::Unchecked);
	if(flags & BUND_REL_ROOT_3)
		ui->rel_roots_3->setCheckState(Qt::Checked);
	else
		ui->rel_roots_3->setCheckState(Qt::Unchecked);
	if(flags & BUND_REL_ROOT_4)
		ui->rel_roots_4->setCheckState(Qt::Checked);
	else
		ui->rel_roots_4->setCheckState(Qt::Unchecked);
	if(flags & BUND_REL_ROOT_5)
		ui->rel_roots_5->setCheckState(Qt::Checked);
	else
		ui->rel_roots_5->setCheckState(Qt::Unchecked);
	if(flags & BUND_REL_ROOT_6)
		ui->rel_roots_6->setCheckState(Qt::Checked);
	else
		ui->rel_roots_6->setCheckState(Qt::Unchecked);
	if(flags & BUND_REL_ROOT_7)
		ui->rel_roots_7->setCheckState(Qt::Checked);
	else
		ui->rel_roots_7->setCheckState(Qt::Unchecked);
	if(flags & BUND_REL_ROOT_8)
		ui->rel_roots_8->setCheckState(Qt::Checked);
	else
		ui->rel_roots_8->setCheckState(Qt::Unchecked);

	if(flags & BUND_REL_PLANT_1)
		ui->rel_planting_1->setCheckState(Qt::Checked);
	else
		ui->rel_planting_1->setCheckState(Qt::Unchecked);
	if(flags & BUND_REL_PLANT_2)
		ui->rel_planting_2->setCheckState(Qt::Checked);
	else
		ui->rel_planting_2->setCheckState(Qt::Unchecked);
	if(flags & BUND_REL_PLANT_3)
		ui->rel_planting_3->setCheckState(Qt::Checked);
	else
		ui->rel_planting_3->setCheckState(Qt::Unchecked);
}


uint64_t TreeDialog::condFlags()
{
	uint64_t flags = 0x0000000000000000;

	if(ui->cond_root_1->isChecked())
		flags |= BUND_COND_ROOT_1;
	if(ui->cond_root_2->isChecked())
		flags |= BUND_COND_ROOT_2;
	if(ui->cond_root_3->isChecked())
		flags |= BUND_COND_ROOT_3;
	if(ui->cond_root_4->isChecked())
		flags |= BUND_COND_ROOT_4;

	if(ui->cond_stem_1->isChecked())
		flags |= BUND_COND_STEM_1;
	if(ui->cond_stem_2->isChecked())
		flags |= BUND_COND_STEM_2;
	if(ui->cond_stem_3->isChecked())
		flags |= BUND_COND_STEM_3;
	if(ui->cond_stem_4->isChecked())
		flags |= BUND_COND_STEM_4;
	if(ui->cond_stem_5->isChecked())
		flags |= BUND_COND_STEM_5;
	if(ui->cond_stem_6->isChecked())
		flags |= BUND_COND_STEM_6;
	if(ui->cond_stem_7->isChecked())
		flags |= BUND_COND_STEM_7;
	if(ui->cond_stem_8->isChecked())
		flags |= BUND_COND_STEM_8;

	if(ui->cond_crown_1->isChecked())
		flags |= BUND_COND_CROWN_1;
	if(ui->cond_crown_2->isChecked())
		flags |= BUND_COND_CROWN_2;
	if(ui->cond_crown_3->isChecked())
		flags |= BUND_COND_CROWN_3;
	if(ui->cond_crown_4->isChecked())
		flags |= BUND_COND_CROWN_4;
	if(ui->cond_crown_5->isChecked())
		flags |= BUND_COND_CROWN_5;
	if(ui->cond_crown_6->isChecked())
		flags |= BUND_COND_CROWN_6;
	if(ui->cond_crown_7->isChecked())
		flags |= BUND_COND_CROWN_7;

	return flags;
}

void TreeDialog::condFlagsToGui(uint64_t flags)
{
	if(flags & BUND_COND_ROOT_1)
		ui->cond_root_1->setCheckState(Qt::Checked);
	else
		ui->cond_root_1->setCheckState(Qt::Unchecked);
	if(flags & BUND_COND_ROOT_2)
		ui->cond_root_2->setCheckState(Qt::Checked);
	else
		ui->cond_root_2->setCheckState(Qt::Unchecked);
	if(flags & BUND_COND_ROOT_3)
		ui->cond_root_3->setCheckState(Qt::Checked);
	else
		ui->cond_root_3->setCheckState(Qt::Unchecked);
	if(flags & BUND_COND_ROOT_4)
		ui->cond_root_4->setCheckState(Qt::Checked);
	else
		ui->cond_root_4->setCheckState(Qt::Unchecked);

	if(flags & BUND_COND_STEM_1)
		ui->cond_stem_1->setCheckState(Qt::Checked);
	else
		ui->cond_stem_1->setCheckState(Qt::Unchecked);
	if(flags & BUND_COND_STEM_2)
		ui->cond_stem_2->setCheckState(Qt::Checked);
	else
		ui->cond_stem_2->setCheckState(Qt::Unchecked);
	if(flags & BUND_COND_STEM_3)
		ui->cond_stem_3->setCheckState(Qt::Checked);
	else
		ui->cond_stem_3->setCheckState(Qt::Unchecked);
	if(flags & BUND_COND_STEM_4)
		ui->cond_stem_4->setCheckState(Qt::Checked);
	else
		ui->cond_stem_4->setCheckState(Qt::Unchecked);
	if(flags & BUND_COND_STEM_5)
		ui->cond_stem_5->setCheckState(Qt::Checked);
	else
		ui->cond_stem_5->setCheckState(Qt::Unchecked);
	if(flags & BUND_COND_STEM_6)
		ui->cond_stem_6->setCheckState(Qt::Checked);
	else
		ui->cond_stem_6->setCheckState(Qt::Unchecked);
	if(flags & BUND_COND_STEM_7)
		ui->cond_stem_7->setCheckState(Qt::Checked);
	else
		ui->cond_stem_7->setCheckState(Qt::Unchecked);
	if(flags & BUND_COND_STEM_8)
		ui->cond_stem_8->setCheckState(Qt::Checked);
	else
		ui->cond_stem_8->setCheckState(Qt::Unchecked);

	if(flags & BUND_COND_CROWN_1)
		ui->cond_crown_1->setCheckState(Qt::Checked);
	else
		ui->cond_crown_1->setCheckState(Qt::Unchecked);
	if(flags & BUND_COND_CROWN_2)
		ui->cond_crown_2->setCheckState(Qt::Checked);
	else
		ui->cond_crown_2->setCheckState(Qt::Unchecked);
	if(flags & BUND_COND_CROWN_3)
		ui->cond_crown_3->setCheckState(Qt::Checked);
	else
		ui->cond_crown_3->setCheckState(Qt::Unchecked);
	if(flags & BUND_COND_CROWN_4)
		ui->cond_crown_4->setCheckState(Qt::Checked);
	else
		ui->cond_crown_4->setCheckState(Qt::Unchecked);
	if(flags & BUND_COND_CROWN_5)
		ui->cond_crown_5->setCheckState(Qt::Checked);
	else
		ui->cond_crown_5->setCheckState(Qt::Unchecked);
	if(flags & BUND_COND_CROWN_6)
		ui->cond_crown_6->setCheckState(Qt::Checked);
	else
		ui->cond_crown_6->setCheckState(Qt::Unchecked);
	if(flags & BUND_COND_CROWN_7)
		ui->cond_crown_7->setCheckState(Qt::Checked);
	else
		ui->cond_crown_7->setCheckState(Qt::Unchecked);
}


int64_t TreeDialog::getID(const QString & value)
{
	bool ok;
	int64_t num = value.toLongLong(&ok);
	if (!ok)
	{
		//cout << "Conversion failed" <<endl;
		return 0;
	}
	return num;
}

uint64_t TreeDialog::getFlags(const QString &value)
{
	bool ok;
	if(!value.startsWith("0x"))
		return 0;
	QString hex = value.mid(2);
	uint64_t flags = hex.toULongLong(&ok, 16);
	if (!ok)
	{
		//cout << "Conversion failed" <<endl;
		return 0;
	}
	return flags;
}

double TreeDialog::getCoor(const QString &value)
{
	bool ok;
	double num = value.toDouble(&ok);
	if (!ok)
	{
		//cout << "Conversion failed" <<endl;
		return 0;
	}
	return num;
}

Qt::CheckState TreeDialog::getCheckState(const QString & value)
{
	if(value == "2")
		return Qt::Checked;
	return Qt::Unchecked;
}

void TreeDialog::on_buttonBox_clicked(QAbstractButton *button)
{
	enum QDialogButtonBox::StandardButton std = ui->buttonBox->standardButton(button);
	if(std == QDialogButtonBox::Ok)
	{
		m_ok_clicked = true;
		accept();
	}
	if(std == QDialogButtonBox::Save)
	{
		QString fileName = QFileDialog::getSaveFileName(this, tr("Save Tree File"),
					m_path.path(), tr("Tree File (*.xml *.csv)"));
		if(fileName.isEmpty())
		{
			// Warnig...
			return;
		}
		QFileInfo info(fileName);
		m_path = info.dir();
		save(fileName);
	}
	if(std == QDialogButtonBox::Open)
	{
		QString fileName = QFileDialog::getOpenFileName(this, tr("Open Tree File"),
					m_path.path(), tr("Tree File (*.xml)"));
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
		QFileInfo info(fileName);
		m_path = info.dir();
		ui->treeWidget->setWindowFilePath(fileName);
		this->setWindowTitle("Trees (" + fileName + ")");
		read(fileName);
	}
	if(std == QDialogButtonBox::Apply)
	{
		QString map = ui->map->text();
		int t_nr = ui->treeNr->value();
		if(!hasTreeItem(map, t_nr))
		{
			addTreeNode(map, QString::number(t_nr));
			TreeElement tree;
			elementToGui(tree);
		}
		m_mode = 0;
		guiToTreelist(ui->map->text(), ui->treeNr->value());
	}
	if(std == QDialogButtonBox::Discard)
	{
		QTreeWidgetItem * item = ui->treeWidget->currentItem();
		if(item == nullptr)
			return;

		QMessageBox msgBox(this);
		QString msg = "  Remove: 'ott " + ui->map->text() + " " + ui->treeNr->text() + "'?  ";
		msgBox.setText(msg);
		msgBox.setStandardButtons(QMessageBox::Ok | QMessageBox::Cancel);
		msgBox.setDefaultButton(QMessageBox::Ok);
		int ret = msgBox.exec();
		if(ret == QMessageBox::Cancel)
		{
			return;
		}

		if(m_tree_map.contains(ui->map->text()))
		{
			//QTreeWidgetItem * imap = getBaseTreeItem(ui->treeWidget->topLevelItem(0), i.key);
			if(m_tree_map[ui->map->text()].contains(ui->treeNr->value()))
			{
				m_tree_map[ui->map->text()].remove(ui->treeNr->value());
				int count = m_tree_map[ui->map->text()].count();
				if(!count)
				{
					m_tree_map.remove(ui->map->text());
				}
			}
		}
		resetTreeItems();
		/*QTreeWidgetItem *parentItem = item->parent();
		if(parentItem == nullptr)
			return;
		QTreeWidgetItem *takenItem = parentItem->takeChild(parentItem->indexOfChild(item));
		delete takenItem;
		return;*/
	}
}

void TreeDialog::on_buttonBox_accepted()
{
	// copy data from gui to db
	QString nr = QString::number(ui->treeNr->value());

	if(ui->map->text().size() && nr.size())
		addTreeNode(ui->map->text(), nr);

	TreeElement * elem = getTreeNodeData(ui->map->text(), nr);
	if((elem == nullptr) || (m_ok_clicked == false))
		return;

	guiToTreelist(ui->map->text(), ui->treeNr->value());

	m_ok_clicked = false;
}

void TreeDialog::on_treeWidget_itemActivated(QTreeWidgetItem *item, int column)
{
	if(item == nullptr)
		return;
	TreeElement tree;
	elementToGui(tree);
	if(item->childCount() == 0)
		;//return;
	QTreeWidgetItem * parent = item->parent();
	if(parent == nullptr)
		return;
	QString base = parent->data(column, Qt::DisplayRole).toString();
	QVariant text = item->data(column, Qt::DisplayRole);
	ui->map->setText(base);
	ui->treeNr->setValue(getID(text.toString()));
	TreeElement * elem = getTreeNodeData(base, text.toString());
	if(elem == nullptr)
		return;
	int id = getID(text.toString());

	elementToGui(m_tree_map[base][id]);
}

void TreeDialog::on_show_scan_clicked()
{
	QString path = m_path.path() + "/" + ui->scan_fname->text();
	if(m_view_scan == nullptr)
	{
		m_view_scan = new ImageViewer(this, path);
	}
	else
		m_view_scan->read(path);
	if(m_view_scan->exec())
	{
	}
}

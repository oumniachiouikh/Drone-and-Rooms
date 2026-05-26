#include "mainwindow.h"
#include "ui_mainwindow.h"
#include <canvas.h>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QFile>
#include <QFileDialog>
#include <QMessageBox>
#include <trianglemesh.h>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    // load initial simple case
    loadJson("../../json/simple.json");
    //loadJson("../../json/arcane.json");
}

MainWindow::~MainWindow()
{
    delete ui;
}


bool MainWindow::loadJson(const QString& title) {
    QFile file(title);
    if (!file.open(QIODevice::ReadOnly)) {
        qWarning() << "Impossible d'ouvrir le fichier:" << title;
        return false;
    }

    QByteArray data = file.readAll();
    file.close();

    QJsonParseError error;
    QJsonDocument doc = QJsonDocument::fromJson(data, &error);
    if (error.error != QJsonParseError::NoError) {
        qWarning() << "Erreur JSON:" << error.errorString();
        return false;
    }
    if (!doc.isObject()) {
        qWarning() << "Le document JSON n'est pas un objet.";
        return false;
    }

    QJsonObject root = doc.object();

    // --- Window ---
    if (root.contains("window") && root["window"].isObject()) {
        QJsonObject win = root["window"].toObject();

        auto origin = win.value("origine").toString().split(",");
        auto size   = win.value("size").toString().split(",");
        QPoint wOrigin={origin[0].toInt(),origin[1].toInt()};
        QSize wSize={size[0].toInt(),size[1].toInt()};
        qDebug() << "Window.origine =" << wOrigin;
        qDebug() << "Window.size    =" << wSize;
        ui->canvas->setWindow(wOrigin,wSize);
    }

    // --- Servers ---
    if (root.contains("servers") && root["servers"].isArray()) {
        int num=0;
        QJsonArray arr = root["servers"].toArray();
        for (const QJsonValue &v : arr) {
            if (!v.isObject()) continue;
            QJsonObject obj = v.toObject();
            Server s;
            s.name = obj.value("name").toString();
            QString pos = obj.value("position").toString();
            auto parts = pos.split(',');
            if (parts.size() == 2)
                s.position = QPoint(parts[0].toInt(), parts[1].toInt());
            s.color = QColor(obj.value("color").toString());
            s.id=num++;
            ui->canvas->servers.append(s);
            qDebug() << "Server:" << s.id << "," << s.name << s.position << s.color;
        }
    }

    // --- Drones ---
    if (root.contains("drones") && root["drones"].isArray()) {
        QJsonArray arr = root["drones"].toArray();

        for (const QJsonValue &v : arr) {
            if (!v.isObject()) continue;
            QJsonObject obj = v.toObject();
           Drone d;
            d.name = obj.value("name").toString();
            QString pos = obj.value("position").toString();
            auto parts = pos.split(',');
            if (parts.size() == 2)
                d.position = Vector2D(parts[0].toInt(), parts[1].toInt());
            QString name = obj.value("target").toString();
            // search name in server list
            d.target=nullptr;
            auto it=ui->canvas->servers.begin();
            while (it!=ui->canvas->servers.end() && it->name!=name) it++;
            if (it!=ui->canvas->servers.end()) {
                d.target=&(*it);
                qDebug() << "Drone:" << d.name << "(" << d.position.x << "," << d.position.y << ") →" << d.target->name;
            } else {
                qDebug() << "error in JsonFile: bad destination name: " << name;
            }
            ui->canvas->drones.append(d);
        }
    }

    createVoronoiMap();
    createServersLinks();
    fillDistanceArray();
    return true;
}

void MainWindow::createVoronoiMap() {
    TriangleMesh mesh(ui->canvas->servers);
    mesh.setBox(ui->canvas->getOrigin(),ui->canvas->getSize());

    auto triangles = mesh.getTriangles();
    auto m_servor = ui->canvas->servers.begin();
    QVector<const Triangle*> tabTri;
    while (m_servor!=ui->canvas->servers.end()) {
        // for all vertices of the mesh
        const Vector2D vert((*m_servor).position.x(),(*m_servor).position.y());
        auto mt_it = triangles->begin();
        tabTri.clear(); // tabTri: list of triangles containing m_vert
        while (mt_it!=triangles->end()) {
            if ((*mt_it).hasVertex(vert)) {
                tabTri.push_back(&(*mt_it));
            }
            mt_it++;
        }
        // find left border
        auto first = tabTri.begin();
        auto tt_it = tabTri.begin();
        bool found=false;
        while (tt_it!=tabTri.end() && !found) {
            auto comp_it = tabTri.begin();
            while (comp_it!=tabTri.end() && (*tt_it)->getNextVertex(vert)!=(*comp_it)->getPrevVertex(vert)) {
                comp_it++;
            }
            if (comp_it==tabTri.end()) {
                first=tt_it;
                found=true;
            }
            tt_it++;
        }
        // create polygon

        //poly->setColor((*m_servor)->color);
        tt_it=first;
        if (found && mesh.isInWindow((*tt_it)->getCenter().x,(*tt_it)->getCenter().y)) { // add a point for the left border
            Vector2D V = (*first)->nextEdgeNormal(vert);
            float k;
            if (V.x > 0) { // (circumCenter+k V).x=width
                k = (mesh.getWindowXmax() - (*first)->getCenter().x) / float(V.x);
            } else {
                k = (mesh.getWindowXmin()-(*first)->getCenter().x) / float(V.x);
            }
            if (V.y > 0) { // (circumCenter+k V).y=height
                k = fmin(k, (mesh.getWindowYmax() - (*first)->getCenter().y) / float(V.y));
            } else {
                k = fmin(k, (mesh.getWindowYmin()-(*first)->getCenter().y) / float(V.y));
            }
            m_servor->area.addVertex(Vector2D((*first)->getCenter() + k * V));
            Vector2D pt = (*first)->getCenter() + k * V;
        }
        auto comp_it = first;
        do {
            m_servor->area.addVertex((*tt_it)->getCenter());
            // search triangle on right of tt_it
            comp_it = tabTri.begin();
            while (comp_it!=tabTri.end() && (*tt_it)->getPrevVertex(vert)!=(*comp_it)->getNextVertex(vert)) {
                comp_it++;
            }
            if (comp_it!=tabTri.end()) tt_it = comp_it;
        } while (tt_it!=first && comp_it!=tabTri.end());
        if (found && mesh.isInWindow((*tt_it)->getCenter())) { // add a point for the right border
            Vector2D V = (*tt_it)->previousEdgeNormal(vert);
            float k;
            if (V.x > 0) { // (circumCenter+k V).x=width
                k = (mesh.getWindowXmax() - (*tt_it)->getCenter().x) / float(V.x);
            } else {
                k = (mesh.getWindowXmin()-(*tt_it)->getCenter().x) / float(V.x);
            }
            if (V.y > 0) { // (circumCenter+k V).y=height
                k = fmin(k, (mesh.getWindowYmax() - (*tt_it)->getCenter().y) / float(V.y));
            } else {
                k = fmin(k, (mesh.getWindowYmin()-(*tt_it)->getCenter().y) / float(V.y));
            }
            m_servor->area.addVertex(Vector2D((*tt_it)->getCenter() + k * V));
            Vector2D pt = (*tt_it)->getCenter() + k * V;
        }
        qDebug() << m_servor->name;
        m_servor->area.clip(mesh.getWindowXmin(),mesh.getWindowYmin(),mesh.getWindowXmax(),mesh.getWindowYmax());
        m_servor->area.triangulate();

        m_servor++;
    }
}

/**
 * @brief check if two points are almost the same
 * @param a first point
 * @param b second point
 * @return true if the points are close enough
 *
 * used to compare floating point coordinates coming from geometry computations
 */
static bool samePoint(const Vector2D &a, const Vector2D &b)
{
    const qreal eps = 1e-4;
    return fabs(a.x - b.x) < eps && fabs(a.y - b.y) < eps;
}


/**
 * @brief create links between servers sharing a common polygon edge
 *
 * for each server polygon this function checks if it shares
 * an edge with another server polygon. if so a link is created
 * between the two corresponding servers.
 */
void MainWindow::createServersLinks() {

    /**
     * @brief remove all previously created links
     *
     * this avoids keeping outdated or duplicated links
     * when reloading or recomputing the graph.
     */
    for (auto &l : ui->canvas->links) {
        delete l;
    }
    ui->canvas->links.clear();

    /**
     * @brief clear link lists stored in each server
     */
    for (auto &s : ui->canvas->servers) {
        s.links.clear();
    }

    /**
     * @brief check if two points are almost identical
     *
     * this comparison allows a small numerical tolerance
     * because voronoi vertices are computed using floating values
     *
     * @param a first point
     * @param b second point
     * @return true if the two points are close enough
     */
    auto closePt = [](const Vector2D &a, const Vector2D &b) { ///< used for the  tolerance
        const double dx = double(a.x) - double(b.x);
        const double dy = double(a.y) - double(b.y);
        return (dx*dx + dy*dy) < 1e-4;
    };

    /**
     * @brief compare each pair of servers to find a common edge
     */
    for (auto itA = ui->canvas->servers.begin(); itA != ui->canvas->servers.end(); ++itA) {
        auto itB = itA;
        ++itB;

        for (; itB != ui->canvas->servers.end(); ++itB) {

            const int nA = itA->area.nbVertices();
            const int nB = itB->area.nbVertices();

            bool foundCommon = false;
            QPair<Vector2D,Vector2D> commonEdge;


            /// check all edges of polygon a against polygon b

            for (int ia = 0; ia < nA && !foundCommon; ++ia) {
                const auto eA = itA->area.getEdge(ia);

                for (int ib = 0; ib < nB && !foundCommon; ++ib) {
                    const auto eB = itB->area.getEdge(ib);


                    /// check if edges have the same orientation

                    const bool sameDir =
                        closePt(eA.first,  eB.first) &&
                        closePt(eA.second, eB.second);


                    /// check if edges have opposite orientation
                    const bool oppDir =
                        closePt(eA.first,  eB.second) &&
                        closePt(eA.second, eB.first);


                    /// common edge found between the two polygons
                    if (sameDir || oppDir) {
                        commonEdge = eA;
                        foundCommon = true;
                    }
                }
            }


            /// create a link if a common edge exists
            if (foundCommon) {
                Link *l = new Link(&(*itA), &(*itB), commonEdge);
                ui->canvas->links.push_back(l);
                itA->links.push_back(l);
                itB->links.push_back(l);
            }
        }
    }
}

void MainWindow::fillDistanceArray() {
    // define a nServers x nServers array
    int nServers = ui->canvas->servers.size();
    distanceArray.resize(nServers);
    for (int i=0; i<nServers; i++) {
        distanceArray[i].resize(nServers);
    }
    // init Servers distanceArray
    for (auto &s:ui->canvas->servers) {
        s.bestDistance.resize(nServers);
        for (int i=0; i<nServers; i++) {
            s.bestDistance[i]={nullptr,0};
        }
    }

    /* Write here the code to compute the distance array for all servers */

    // set first step Destinations

    /**
     * @brief initialize the first destination of each drone
     *
     * each drone checks which server area it is currently in
     * and sets its destination to the center of this server.
     */
    for (auto &d : ui->canvas->drones) {
        Server *s = d.overflownArea(ui->canvas->servers);

        /** if the drone is inside a server area, go to its center */
        if (s) {
            d.destination = Vector2D(s->position.x(), s->position.y());
        }
    }

    /**
     * @brief compute shortest paths from each server to all others
     *
     * this loop applies a dijkstra-like algorithm for each server
     * in order to fill the routing table.
     */
    for (int s = 0; s < nServers; ++s) {

        /** mark visited servers */
        QVector<bool> visited(nServers, false);

        /** store shortest distances from server s */
        QVector<double> dist(nServers, std::numeric_limits<double>::infinity());

        /** store the first link to take to reach each destination */
        QVector<Link*> firstLink(nServers, nullptr);

        /** distance from s to itself is zero */
        dist[s] = 0.0;
        bool found = true;

        /**
         * @brief main loop of the shortest path computation
         */
        for (int iter = 0; iter < nServers && found; ++iter) {

            int u = -1;
            double best = std::numeric_limits<double>::infinity();
            found = false;

            /**
             * @brief select the unvisited server with the smallest distance
             */
            for (int i = 0; i < nServers; ++i) {
                if (!visited[i] && dist[i] < best) {
                    best = dist[i];
                    u = i;
                    found = true;
                }
            }

            /** no reachable server left */
            if (!found)
                continue;

            /** mark the selected server as visited */
            visited[u] = true;
            Server *Su = &ui->canvas->servers[u];

            /**
             * @brief relax all links connected to the current server
             */
            for (Link * const &l : Su->links) {

                /** get the server on the other side of the link */
                Server *Sv = (l->getNode1() == Su)
                                 ? l->getNode2()
                                 : l->getNode1();

                int v = Sv->id;
                double newDist = dist[u] + l->getDistance();

                /**
                 * @brief update distance and first link if a shorter path is found
                 */
                if (newDist < dist[v]) {
                    dist[v] = newDist;

                    /** store the first link to take from s toward v */
                    firstLink[v] = (u == s) ? l : firstLink[u];
                }
            }
        }

        /**
         * @brief store results into distance and routing tables
         */
        for (int t = 0; t < nServers; ++t) {
            distanceArray[s][t] = dist[t];
            ui->canvas->servers[s].bestDistance[t] =
                { firstLink[t], (qreal)dist[t] };
        }
    }


}

void MainWindow::update() {
    static int last=elapsedTimer.elapsed();
    int current=elapsedTimer.elapsed();
    int dt=current-last;
    // update positions of drones
    for (auto &drone:ui->canvas->drones) {
        drone.move(dt/1000.0);
    }
    ui->canvas->repaint();
}

void MainWindow::on_actionShow_graph_triggered(bool checked) {
    ui->canvas->showGraph=checked;
    ui->canvas->repaint();
}


void MainWindow::on_actionMove_drones_triggered() {
    timer = new QTimer(this);
    timer->setInterval(100);
    connect(timer,SIGNAL(timeout()),this,SLOT(update()));
    timer->start();

    elapsedTimer.start();
}


void MainWindow::on_actionQuit_triggered() {
    QApplication::quit();
}


void MainWindow::on_actionCredits_triggered() {
    QMessageBox::information(this,"About DroneAndRooms program",
                             "My tiny project.\nCredit Benoît Piranda. \nEdited by Cynthia and Oumnia");
}


void MainWindow::on_actionLoad_triggered() {
    auto fileName = QFileDialog::getOpenFileName(this,tr("Open json description file"), "../../data", tr("JSON Files (*.json)"));
    if (!fileName.isEmpty()) {
        ui->canvas->clear();
        loadJson(fileName);
        ui->canvas->update();
    }
}


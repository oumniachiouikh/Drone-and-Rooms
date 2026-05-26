#include "serveranddrone.h"
#include <QDebug>

Link::Link(Server *n1,Server *n2,const QPair<Vector2D,Vector2D> &edge):
    node1(n1),node2(n2) {
    // computation of the length of the link
    Vector2D center=0.5*(edge.first+edge.second);
    distance = (center-Vector2D(n1->position.x(),n1->position.y())).length();
    distance += (center-Vector2D(n2->position.x(),n2->position.y())).length();
    edgeCenter=QPointF(center.x,center.y);
}

void Link::draw(QPainter &painter) {
    painter.drawLine(node1->position,edgeCenter);
    painter.drawLine(node2->position,edgeCenter);
}

/* Motions of the drone to reach the "destination" position*/
void Drone::move(qreal dt) {
    Vector2D dir=destination-position;
    double d=dir.length();

    if (d<slowDownDistance) {
        speed=(d*speedLocal/slowDownDistance)*dir;
    } else {
        speed+=(accelation*dt/d)*dir;
        if (speed.length()>speedMax) {
            speed.normalize();
            speed*=speedMax;
        }
    }
    // new position and orientation of the drone
    position+=(dt*speed);
   //Vector2D Vn = (1.0/speed.length())*speed;


    double sl = speed.length();
    if (sl < 1e-4) {
        return;
    }
    Vector2D Vn = (1.0/sl) * speed;


    if (Vn.y==0) {
        if (Vn.x>0) {
            azimut = -90;
        } else {
            azimut = 90.0;
        }
    } else if (Vn.y>0) {
        azimut = 180.0-180.0*atan(Vn.x/Vn.y)/M_PI;
    } else {
        azimut = -180.0*atan(Vn.x/Vn.y)/M_PI;
    }

    /* Write here your code that manages drone trajectories */

    ///
    /// 1: the drone moves toward its current destination using the motion law above
    ///  2: when the drone reaches the destination it must decide the next step
    /// 3: from a server cente the drone goes to the door
    /// 4: from the door the drone crosses to the next server and goes to its center

    /// step 0: if we are not close enough to the destination keep moving
    if ((destination - position).length() > minDistance) {
        return;
    }

    /// step 1: if we dnt know the current server area we cannot route safely
    if (!connectedTo) {
        destination = position;
        speed = Vector2D(0,0);
        return;
    }

    /// step 2: if we reached the final target server the drone stops
    if (target && connectedTo == target) {
        destination = position;
        speed = Vector2D(0,0);
        return;
    }

    /// step 3: compute the current server center position
    const Vector2D curServerPos(connectedTo->position.x(), connectedTo->position.y());

    /// step 4: case a. here we are at a server center
    const qreal epsServer = 1.0; ///< 1 pixel tolerance
    if ((destination - curServerPos).length() < epsServer) {

        /// step 4.1: if no target is defined stop
        if (!target) {
            destination = position;
            speed = Vector2D(0,0);
            return;
        }

        /// step 4.2: read the routing table to know which link to take to reach the target
        Link *next = connectedTo->bestDistance[target->id].first;

        /// step 4.3: if there is no path stop
        if (!next) {
            destination = position;
            speed = Vector2D(0,0);
            return;
        }

        /// step 4.4 (rule 3): go to the middle of the common edge
        destination = next->getEdgeCenter();
        return;
    }

    /// step 5: case b. here we are at a doo so we must find which link we crossed
    const qreal epsDoor = 1.0;
    Link *crossed = nullptr;

    /// step 5.1: search the link whose door center matches our current destination
    for (Link * const &l : connectedTo->links) {
        /// step 5.2: ignore null pointers if any
        if (!l) continue;

        /// step 5.3: if the door center is the same as our destination the crossed link is found
        if ((l->getEdgeCenter() - destination).length() < epsDoor) {
            crossed = l;
        }
    }

    /// step 6: if we cannot identify the crossed link thebn stop (should not happen in real ;))
    if (!crossed) {
        destination = position;
        speed = Vector2D(0,0);
        return;
    }

    /// step 7 (rule 4): switch to the other server and set destination to its center
    Server *other = (crossed->getNode1() == connectedTo) ? crossed->getNode2() : crossed->getNode1();
    connectedTo = other;
    destination = Vector2D(other->position.x(), other->position.y());

}

Server* Drone::overflownArea(QList<Server>& list) {
    auto it=list.begin();
    while (it!=list.end() && !it->area.contains(position)) {
        it++;
    }
    connectedTo= it!=list.end()?&(*it):nullptr;
    return connectedTo;
}

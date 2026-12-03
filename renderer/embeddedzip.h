#pragma once

#include <QByteArrayView>
#include <QFile>
#include <QList>

QList<QByteArrayView> embeddedZips(QFile &file);

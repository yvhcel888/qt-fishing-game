#pragma once
#include <QApplication>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QWidget>
#include <QLineEdit>
#include <QPropertyAnimation>
#include <QEasingCurve>
#include <QPainter>
#include <QConicalGradient>
#include <QColor>
#include <QGraphicsDropShadowEffect>
#include <QTimer>
#include <QRadialGradient>
#include <QStackedWidget>
#include <QMessageBox>
#include <QInputDialog>
#include <cmath>
#include "sql/sql.h"
#include "md5/md5.h"
#include <QMouseEvent>
#include <QPainterPath>
#include <random>
#include <algorithm>
#include<QDir>
#include <QPixmap>
#include <QFile>
#include <QComboBox>
int create_ui(int argc, char* argv[]);
void create_start(const string& user);
void to_store(const string& user);
void select_map(MYSQL* conn,string user);
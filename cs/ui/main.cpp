// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#include "mainwindow.h"
#include "startprogram.h"

int main(int argc, char *argv[])
{
    return startProgram<MainWindow>("Colin-cs", argc, argv);
}

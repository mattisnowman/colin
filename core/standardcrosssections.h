// Copyright (C) 2026 Matthias Rauter (matthias@rauter.it), SPDX-License-Identifier: GPL-3.0-or-later

#ifndef STANDARDCROSSSECTIONS_H
#define STANDARDCROSSSECTIONS_H

#include <QList>
#include <QMap>

#include "crosssection.h"

/* A, I (strong axis) and h of steel beams by the name of the series, calculated from
 * the dimensions in EN 10365:2026, table 1 (IPE) and table 2 (HE), the first pages are in
 * https://cdn.standards.iteh.ai/samples/sist/sist-en-10365-2026/69513067a5264e86bca22bf2c2e586d2/sist-en-10365-2026.pdf
 * The norm has no radius of the fillets, it is from ArcelorMittal, "Sections and Merchant
 * Bars", sales programme 2024-1, pages 48 to 61. There, I is rounded down:
 * https://sections.arcelormittal.com/repository2/Sections/Sections_MB_ArcelorMittal_FR_EN_DE.pdf */
inline const QMap<QString, QList<CrossSection>> &standardCrossSections()
{
    static const QMap<QString, QList<CrossSection>> all = {
        {"HEA",
         {{2.124e-3, 3.492e-6, 0.096, "HEA 100"},
          {2.534e-3, 6.062e-6, 0.114, "HEA 120"},
          {3.142e-3, 1.033e-5, 0.133, "HEA 140"},
          {3.877e-3, 1.673e-5, 0.152, "HEA 160"},
          {4.525e-3, 2.51e-5, 0.171, "HEA 180"},
          {5.383e-3, 3.692e-5, 0.19, "HEA 200"},
          {6.434e-3, 5.41e-5, 0.21, "HEA 220"},
          {7.684e-3, 7.763e-5, 0.23, "HEA 240"},
          {8.682e-3, 1.045e-4, 0.25, "HEA 260"},
          {9.726e-3, 1.367e-4, 0.27, "HEA 280"},
          {1.125e-2, 1.826e-4, 0.29, "HEA 300"},
          {1.244e-2, 2.293e-4, 0.31, "HEA 320"},
          {1.335e-2, 2.769e-4, 0.33, "HEA 340"},
          {1.428e-2, 3.309e-4, 0.35, "HEA 360"},
          {1.59e-2, 4.507e-4, 0.39, "HEA 400"},
          {1.78e-2, 6.372e-4, 0.44, "HEA 450"},
          {1.975e-2, 8.697e-4, 0.49, "HEA 500"},
          {2.118e-2, 1.119e-3, 0.54, "HEA 550"},
          {2.265e-2, 1.412e-3, 0.59, "HEA 600"},
          {2.416e-2, 1.752e-3, 0.64, "HEA 650"},
          {2.605e-2, 2.153e-3, 0.69, "HEA 700"},
          {2.858e-2, 3.034e-3, 0.79, "HEA 800"},
          {3.205e-2, 4.221e-3, 0.89, "HEA 900"},
          {3.468e-2, 5.538e-3, 0.99, "HEA 1000"}}},
        {"HEB",
         {{2.604e-3, 4.495e-6, 0.1, "HEB 100"},
          {3.401e-3, 8.644e-6, 0.12, "HEB 120"},
          {4.296e-3, 1.509e-5, 0.14, "HEB 140"},
          {5.425e-3, 2.492e-5, 0.16, "HEB 160"},
          {6.525e-3, 3.831e-5, 0.18, "HEB 180"},
          {7.808e-3, 5.696e-5, 0.2, "HEB 200"},
          {9.104e-3, 8.091e-5, 0.22, "HEB 220"},
          {1.06e-2, 1.126e-4, 0.24, "HEB 240"},
          {1.184e-2, 1.492e-4, 0.26, "HEB 260"},
          {1.314e-2, 1.927e-4, 0.28, "HEB 280"},
          {1.491e-2, 2.517e-4, 0.3, "HEB 300"},
          {1.613e-2, 3.082e-4, 0.32, "HEB 320"},
          {1.709e-2, 3.666e-4, 0.34, "HEB 340"},
          {1.806e-2, 4.319e-4, 0.36, "HEB 360"},
          {1.978e-2, 5.768e-4, 0.4, "HEB 400"},
          {2.18e-2, 7.989e-4, 0.45, "HEB 450"},
          {2.386e-2, 1.072e-3, 0.5, "HEB 500"},
          {2.541e-2, 1.367e-3, 0.55, "HEB 550"},
          {2.7e-2, 1.71e-3, 0.6, "HEB 600"},
          {2.863e-2, 2.106e-3, 0.65, "HEB 650"},
          {3.064e-2, 2.569e-3, 0.7, "HEB 700"},
          {3.342e-2, 3.591e-3, 0.8, "HEB 800"},
          {3.713e-2, 4.941e-3, 0.9, "HEB 900"},
          {4e-2, 6.447e-3, 1, "HEB 1000"}}},
        {"IPE",
         {{7.643e-4, 8.014e-7, 0.08, "IPE 80"},
          {1.032e-3, 1.71e-6, 0.1, "IPE 100"},
          {1.321e-3, 3.178e-6, 0.12, "IPE 120"},
          {1.643e-3, 5.412e-6, 0.14, "IPE 140"},
          {2.009e-3, 8.693e-6, 0.16, "IPE 160"},
          {2.395e-3, 1.317e-5, 0.18, "IPE 180"},
          {2.848e-3, 1.943e-5, 0.2, "IPE 200"},
          {3.337e-3, 2.772e-5, 0.22, "IPE 220"},
          {3.912e-3, 3.892e-5, 0.24, "IPE 240"},
          {4.595e-3, 5.79e-5, 0.27, "IPE 270"},
          {5.381e-3, 8.356e-5, 0.3, "IPE 300"},
          {6.261e-3, 1.177e-4, 0.33, "IPE 330"},
          {7.273e-3, 1.627e-4, 0.36, "IPE 360"},
          {8.446e-3, 2.313e-4, 0.4, "IPE 400"},
          {9.882e-3, 3.374e-4, 0.45, "IPE 450"},
          {1.155e-2, 4.82e-4, 0.5, "IPE 500"},
          {1.344e-2, 6.712e-4, 0.55, "IPE 550"},
          {1.56e-2, 9.208e-4, 0.6, "IPE 600"}}}};
    return all;
}

#endif // STANDARDCROSSSECTIONS_H

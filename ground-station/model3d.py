"""Modelo 3D simplificado del satélite, basado en el CAD de Onshape.

Cuerpo cilíndrico con cuatro brazos (paneles curvos con la bisagra abajo) que se
abren 90°. No es la geometría exacta del CAD: es un dibujo para ver la orientación.
"""

import numpy as np
import pyqtgraph.opengl as gl
from PySide6.QtCore import QTimer
from PySide6.QtGui import QMatrix4x4

BODY = (0.56, 0.66, 0.75, 1)
ARM = (0.45, 0.57, 0.70, 1)
CORE = (0.20, 0.21, 0.28, 1)
LID = (0.68, 0.68, 0.72, 1)
BLUE = (0.25, 0.42, 0.85, 1)
ORANGE = (0.76, 0.46, 0.18, 1)
BLACK = (0.10, 0.10, 0.12, 1)
RED = (0.62, 0.10, 0.08, 1)

LIGHT = np.array([0.67, 0.33, 0.66])   # dirección de la luz

ARM_OPEN_DEG = 90.0
# Alturas de la parte central, donde van los brazos
ARM_BOTTOM, ARM_TOP = -0.9, 0.9


def surface(points: np.ndarray, color) -> gl.GLMeshItem:
    """Malla a partir de una rejilla de puntos [filas, columnas, xyz]."""
    rows, cols, _ = points.shape
    faces = []
    for r in range(rows - 1):
        for c in range(cols - 1):
            a, b = r * cols + c, (r + 1) * cols + c
            faces += [(a, a + 1, b), (b, a + 1, b + 1)]
    vertexes, faces = points.reshape(-1, 3), np.array(faces)

    # Sombreado propio y suave: el de pyqtgraph dejaba el modelo casi negro
    a, b, c = (vertexes[faces[:, i]] for i in range(3))
    normals = np.cross(b - a, c - a)
    normals /= np.maximum(np.linalg.norm(normals, axis=1, keepdims=True), 1e-9)
    light = 0.70 + 0.35 * np.abs(normals @ LIGHT)
    colors = np.ones((len(faces), 4))
    colors[:, :3] = np.clip(np.outer(light, color[:3]), 0, 1)

    mesh = gl.MeshData(vertexes=vertexes, faces=faces, faceColors=colors)
    return gl.GLMeshItem(meshdata=mesh, smooth=False, shader=None)


def tube(radius, z0, z1, color, start=0.0, end=360.0, center=(0.0, 0.0), steps=48) -> gl.GLMeshItem:
    """Pared de cilindro (entera o solo un sector)."""
    angle = np.radians(np.linspace(start, end, steps))
    ring = np.stack([center[0] + radius * np.cos(angle), center[1] + radius * np.sin(angle)], axis=1)
    return surface(np.array([np.column_stack([ring, np.full(steps, z)]) for z in (z0, z1)]), color)


def disc(radius, z, color, inner=0.0, center=(0.0, 0.0), steps=48) -> gl.GLMeshItem:
    angle = np.linspace(0, 2 * np.pi, steps)
    return surface(np.array([
        np.column_stack([center[0] + r * np.cos(angle), center[1] + r * np.sin(angle), np.full(steps, z)])
        for r in (inner, radius)
    ]), color)


class SatelliteView(gl.GLViewWidget):
    def __init__(self):
        super().__init__()
        self.setBackgroundColor("w")
        self.setCameraPosition(distance=12, elevation=30, azimuth=20)

        self.body = []
        # Tramos superior e inferior
        for z0, z1 in ((-2.2, ARM_BOTTOM), (ARM_TOP, 2.2)):
            self.body += [tube(1.0, z0, z1, BODY), disc(1.0, z0, BODY), disc(1.0, z1, BODY)]
        self.body += [
            tube(0.5, ARM_BOTTOM, ARM_TOP, CORE),             # interior de la parte central
            disc(1.0, 2.21, LID),                             # tapa
            disc(0.68, 2.22, BLUE),
            disc(1.22, -1.55, ORANGE), disc(1.22, -1.80, ORANGE), tube(1.22, -1.80, -1.55, ORANGE),
        ]
        # Muelles de la tapa
        for degrees in (40, 165, 290):
            x, y = 0.78 * np.cos(np.radians(degrees)), 0.78 * np.sin(np.radians(degrees))
            self.body.append(tube(0.17, 2.22, 2.38, LID, center=(x, y), steps=16))
        # Varillas negras
        for degrees in (45, 225):
            x, y = 1.09 * np.cos(np.radians(degrees)), 1.09 * np.sin(np.radians(degrees))
            self.body += [tube(0.07, -1.9, 2.0, BLACK, center=(x, y), steps=12),
                          disc(0.07, 2.0, BLACK, center=(x, y), steps=12)]
        # Botón rojo, en el hueco entre dos brazos
        button = tube(0.17, 0.0, 0.28, RED, steps=16, center=(0.68, -0.68))
        self.body += [button, disc(0.17, 0.28, RED, center=(0.68, -0.68), steps=16)]

        self.arms = [(tube(1.01, ARM_BOTTOM, ARM_TOP, ARM, a - 34, a + 34, steps=16), a)
                     for a in (0, 90, 180, 270)]

        for item in self.body + [item for item, _ in self.arms]:
            self.addItem(item)

        self._target = np.zeros(4)    # pitch, roll, yaw, apertura de los brazos
        self._current = np.zeros(4)
        self._apply()
        # Llega un dato por segundo: se interpola para que se mueva sin parar
        self._timer = QTimer(self, timeout=self._animate)
        self._timer.start(33)

    def set_state(self, pitch: float, roll: float, yaw: float, arms_open: bool) -> None:
        self._target = np.array([pitch, roll, yaw, ARM_OPEN_DEG if arms_open else 0.0])

    def _animate(self) -> None:
        delta = self._target - self._current
        delta[2] = (delta[2] + 180) % 360 - 180   # el yaw gira por el camino corto
        if np.abs(delta).max() < 0.05:
            return
        self._current += delta * 0.09
        self._apply()

    def _apply(self) -> None:
        pitch, roll, yaw, opening = (float(v) for v in self._current)
        base = QMatrix4x4()
        base.rotate(yaw, 0, 0, 1)
        base.rotate(pitch, 0, 1, 0)
        base.rotate(roll, 1, 0, 0)
        for item in self.body:
            item.setTransform(base)
        for item, degrees in self.arms:
            c, s = float(np.cos(np.radians(degrees))), float(np.sin(np.radians(degrees)))
            matrix = QMatrix4x4(base)
            matrix.translate(c, s, ARM_BOTTOM)       # bisagra
            matrix.rotate(opening, -s, c, 0)         # gira hacia fuera
            matrix.translate(-c, -s, -ARM_BOTTOM)
            item.setTransform(matrix)

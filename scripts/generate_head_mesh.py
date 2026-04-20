import trimesh
import numpy as np
import json
import os


def generate_head_json():
    stl_path = os.path.expanduser("~/Downloads/head_model.stl")
    out_dir = os.path.expanduser("~/Documents/Signal Studio/Resources")
    os.makedirs(out_dir, exist_ok=True)
    out_path = os.path.join(out_dir, "head_mesh.json")

    print(f"Chargement du modèle : {stl_path}")
    mesh = trimesh.load(stl_path, force="mesh")

    # 1. CORRECTION DES AXES
    coords_raw = mesh.vertices
    coords = np.column_stack((coords_raw[:, 0], coords_raw[:, 2], coords_raw[:, 1]))
    mesh.vertices = coords

    # 2. ROTATION POUR VUE DE FACE (Le seul ajout par rapport à ta version qui marchait)
    # On tourne la tête de 90 degrés pour que la découpe en Z se fasse d'une oreille à l'autre
    rotation_matrix = trimesh.transformations.rotation_matrix(np.pi / 2, [0, 1, 0])
    mesh.apply_transform(rotation_matrix)

    # 3. CENTRAGE ET NORMALISATION
    coords = mesh.vertices
    coords -= coords.mean(axis=0)
    max_norm = np.linalg.norm(coords, axis=1).max()
    if max_norm > 0:
        coords /= max_norm
    mesh.vertices = coords

    # 4. DÉCOUPE EN TRANCHES Z (L'ancienne logique fiable)
    z_min, z_max = coords[:, 2].min(), coords[:, 2].max()
    num_slices = 60  # J'ai augmenté un peu le nombre de lignes pour plus de détails sur le visage
    z_levels = np.linspace(z_min + 0.02, z_max - 0.02, num_slices)

    contours_data = []

    print("Découpage des tranches (vue de face)...")
    for z in z_levels:
        slice_2d = mesh.section(plane_origin=[0, 0, z], plane_normal=[0, 0, 1])
        if slice_2d is not None:
            for entity in slice_2d.entities:
                points_2d = slice_2d.vertices[entity.points]
                contours_data.append(
                    {
                        "z_level": round(float(z), 4),
                        "points": [[round(float(p[0]), 4), round(float(p[1]), 4)] for p in points_2d],
                    }
                )

    # 5. EXPORTATION
    json_data = {
        "contours": contours_data,
    }

    with open(out_path, "w") as f:
        json.dump(json_data, f, indent=2)

    print(f"Succès ! Fichier généré avec {len(contours_data)} polylignes.")


if __name__ == "__main__":
    generate_head_json()

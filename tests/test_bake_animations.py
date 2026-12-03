import importlib.util
import pathlib
import unittest

ROOT = pathlib.Path(__file__).resolve().parents[1]
SPEC = importlib.util.spec_from_file_location("bake_animations", ROOT / "tools" / "bake_animations.py")
BAKER = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(BAKER)


class RenderWareMatrixTests(unittest.TestCase):
    def test_dff_basis_is_transposed_for_column_vectors(self):
        # A 90-degree Z rotation represented in RenderWare's row-vector basis.
        frame = {
            "rotation_matrix": [0.0, -1.0, 0.0,
                                1.0,  0.0, 0.0,
                                0.0,  0.0, 1.0],
            "position": [3.0, 4.0, 5.0],
        }
        m = BAKER.local_matrix(frame, None)
        self.assertEqual(m, [
            0.0, 1.0, 0.0, 3.0,
            -1.0, 0.0, 0.0, 4.0,
            0.0, 0.0, 1.0, 5.0,
            0.0, 0.0, 0.0, 1.0,
        ])

    def test_animation_override_preserves_bind_translation(self):
        frame = {
            "rotation_matrix": [1.0, 0.0, 0.0,
                                0.0, 1.0, 0.0,
                                0.0, 0.0, 1.0],
            "position": [1.25, -2.0, 3.5],
        }
        m = BAKER.local_matrix(frame, {
            "rotation_xyzw": [0.0, 0.0, 0.0, 1.0],
        })
        self.assertEqual(m[3], 1.25)
        self.assertEqual(m[7], -2.0)
        self.assertEqual(m[11], 3.5)


if __name__ == "__main__":
    unittest.main()

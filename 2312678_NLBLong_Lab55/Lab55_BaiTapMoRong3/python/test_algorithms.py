"""Kiem thu toan hoc cho server Lab55; chay: python python/test_algorithms.py."""
import unittest
import importlib.util
from pathlib import Path
import numpy as np

spec=importlib.util.spec_from_file_location('fl55_under_test',Path(__file__).with_name('fl_server.py'))
fl=importlib.util.module_from_spec(spec)
spec.loader.exec_module(fl)

class TestFL55(unittest.TestCase):
    def test_feature_shape_and_finite(self):
        T=np.array([18.,29.,34.]); H=np.array([65.,80.,90.])
        X,y=fl.make_xy(T,H,fl.FEATURES)
        self.assertEqual(X.shape,(3,fl.FEATURES))
        self.assertEqual(y.shape,(3,))
        self.assertTrue(np.isfinite(X).all() and np.isfinite(y).all())
        if fl.FEATURES==4:
            np.testing.assert_allclose(X[:,3],(T/50)**2)

    def test_fedavg_weighted_by_n(self):
        u=[dict(n=2,w=[0.,0.]),dict(n=6,w=[4.,8.])]
        np.testing.assert_allclose(fl.fedavg(u,2),[3.,6.])

    def test_gradient_local_decreases_mse(self):
        T=np.array([16.,18.,20.,28.,30.,33.]);H=np.array([55.,65.,70.,75.,85.,90.])
        X,y=fl.make_xy(T,H,fl.FEATURES)
        w=np.zeros(fl.FEATURES+1)
        w2=fl.local_sgd(w,X,y,0.05,30,np.random.default_rng(42))
        self.assertLess(fl.mse(w2,X,y),fl.mse(w,X,y))

    def test_prox_mu0_matches_fedavg(self):
        T=np.array([15.,20.,30.]);H=np.array([60.,70.,80.])
        X,y=fl.make_xy(T,H,fl.FEATURES)
        w=np.ones(fl.FEATURES+1)*0.1
        a=fl.local_sgd(w,X,y,0.03,5,np.random.default_rng(123),mu=0.0)
        b=fl.local_sgd(w,X,y,0.03,5,np.random.default_rng(123))
        np.testing.assert_allclose(a,b)
        if fl.VARIANT=='fedprox':
            c=fl.local_sgd(w,X,y,0.03,5,np.random.default_rng(123),mu=0.3)
            self.assertGreater(float(np.linalg.norm(a-c)),1e-7)

    def test_noise_clip(self):
        w0=np.zeros(fl.FEATURES+1); wl=np.ones_like(w0)*10
        clipped=fl.noisy_update(wl,w0,0.5,0.0,np.random.default_rng(1))
        self.assertAlmostEqual(float(np.linalg.norm(clipped-w0)),0.5,places=7)
        if fl.VARIANT=='dp':
            noisy=fl.noisy_update(wl,w0,0.5,0.1,np.random.default_rng(1))
            self.assertFalse(np.allclose(clipped,noisy))

if __name__=='__main__':
    unittest.main(verbosity=2)

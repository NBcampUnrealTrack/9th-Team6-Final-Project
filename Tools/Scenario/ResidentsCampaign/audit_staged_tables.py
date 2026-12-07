"""Recheck resolved real-world anchor references without recreating skill assets."""
import importlib
import prepare_runtime_assets

def main():importlib.reload(prepare_runtime_assets).main(build_gas=False)

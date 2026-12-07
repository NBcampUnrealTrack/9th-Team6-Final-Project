"""Read the published catalog, never substitute staging tables or modify assets."""
import sys, traceback
from pathlib import Path
sys.path.insert(0, str(Path(__file__).resolve().parent))
from common import *
import unreal as u

try:
    catalog = u.load_asset('/Game/IsekaiClass/Data/DataAsset/DA_IC_DefinitionCatalog')
    tables, exports = [], {}
    for binding in catalog.get_editor_property('tables'):
        table = binding.table
        if not isinstance(table, u.DataTable):
            table = u.load_asset(str(table))
        assert table, str(binding)
        tables.append(u.ICDefinitionTable(type=binding.type, table=table))
        exports[table.get_name()] = json.loads(u.DataTableFunctionLibrary.export_data_table_to_json_string(table))
    issues = u.ICDefinitionLibrary.get_validation_issues(tables, True)
    findings = [dict(severity=str(i.severity), table=i.table, row=str(i.row), field=i.field, reason=i.reason) for i in issues]
    write_json(WORK/'LiveCatalogAudit.json', dict(issues=findings, tables={k:len(v) for k,v in exports.items()}))
    write_json(WORK/'LiveCatalogExport.json', exports)
    u.log('IC_LIVE_CATALOG_AUDIT '+str(len(findings)))
except Exception:
    write_json(WORK/'LiveCatalogAuditError.json', dict(error=traceback.format_exc()))
    raise
finally:
    u.SystemLibrary.quit_editor()

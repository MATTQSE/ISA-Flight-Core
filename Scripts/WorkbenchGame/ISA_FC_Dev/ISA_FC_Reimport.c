//! Rebuilds the xob of every FBX (and with -isaExt=fbx,png the edds of every PNG) under a folder of this addon, from the command line:
//! -wbModule=ResourceManager -plugin=ISA_FC_ReimportPlugin -isaRoot=Assets/Vehicles/Planes/F16C [-isaExt=fbx,png] (tools/reimport.ps1)
[WorkbenchPluginAttribute(name: "ISA FC Reimport", wbModules: {"ResourceManager"}, awesomeFontCode: 0xf021)]
class ISA_FC_ReimportPlugin : WorkbenchPlugin
{
	protected ref array<string> m_aFiles = {};

	protected void Found(ResourceName resource, string file)
	{
		m_aFiles.Insert(file);
	}

	override void RunCommandline()
	{
		ResourceManager manager = Workbench.GetModule(ResourceManager);
		string root = "Assets/Vehicles/Planes/F16C";
		manager.GetCmdLine("-isaRoot", root);
		root.Replace("\"", "");
		SearchResourcesFilter filter = new SearchResourcesFilter();
		filter.rootPath = "$ISA_FlightCore:" + root;
		string ext = "fbx";
		manager.GetCmdLine("-isaExt", ext);
		ext.Replace("\"", "");
		array<string> exts = {};
		ext.Split(",", exts, true);
		filter.fileExtensions = exts;
		ResourceDatabase.SearchResources(filter, Found);
		PrintFormat("ISA_FC_REIMPORT start %1 files under %2", m_aFiles.Count(), filter.rootPath);
		// the rebuild runs on after this call returns: tools/reimport.ps1 closes Workbench once every xob is newer than its fbx
		manager.RebuildResourceFiles(m_aFiles, "PC");
		PrintFormat("ISA_FC_REIMPORT queued %1", m_aFiles.Count());
	}
}

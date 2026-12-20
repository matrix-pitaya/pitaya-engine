using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Text;
using Microsoft.CodeAnalysis;
using Microsoft.CodeAnalysis.CSharp;
using Mono.Cecil;

namespace Pitaya.Editor
{
    // Runs in a separate Mono process. Inspecting a script never executes game code.
    internal static class ScriptTool
    {
        private static readonly Encoding Utf8 = new UTF8Encoding(false);

        private static int Main(string[] args)
        {
            if (args.Length != 3)
                return 1;

            string output = args[2];
            using (var diagnostics = new StreamWriter(Path.Combine(output, "diagnostics.txt"), false, Utf8))
            {
                try
                {
                    string assembly = args[1];
                    if (args[0] == "build")
                    {
                        assembly = Path.Combine(output, "GameLogic.dll");
                        if (!Compile(output, assembly, diagnostics))
                            return 1;
                    }

                    using (var module = ModuleDefinition.ReadModule(assembly))
                    {
                        var names = module.Types.Where(IsScript).Select(type => type.FullName);
                        File.WriteAllLines(Path.Combine(output, "types.txt"), names, Utf8);
                    }
                    return 0;
                }
                catch (Exception error)
                {
                    diagnostics.WriteLine(error.Message);
                    return 1;
                }
            }
        }

        private static bool Compile(string output, string assembly, TextWriter diagnostics)
        {
            string engine = AppDomain.CurrentDomain.BaseDirectory;
            string framework = Path.Combine(engine, "mono", "lib", "mono", "4.7.2-api");
            var references = new List<MetadataReference>();
            foreach (string name in new[] { "mscorlib", "System", "System.Core", "System.Data", "System.Drawing",
                "System.Numerics", "System.Runtime.Serialization", "System.Xml", "System.Xml.Linq", "System.IO.Compression.FileSystem" })
            {
                references.Add(MetadataReference.CreateFromFile(Path.Combine(framework, name + ".dll")));
            }
            references.Add(MetadataReference.CreateFromFile(Path.Combine(engine, "Pitaya.ScriptCore.dll")));

            var options = new CSharpParseOptions(LanguageVersion.CSharp7_3, preprocessorSymbols: new[] { "TRACE", "NETFRAMEWORK", "NET472" });
            var sources = File.ReadLines(Path.Combine(output, "sources.txt"))
                .Select(path => CSharpSyntaxTree.ParseText(File.ReadAllText(path), options, path, Utf8));
            var program = CSharpCompilation.Create("GameLogic", sources, references,
                new CSharpCompilationOptions(OutputKind.DynamicallyLinkedLibrary, optimizationLevel: OptimizationLevel.Release));
            using (var file = File.Create(assembly))
            {
                var result = program.Emit(file);
                foreach (var diagnostic in result.Diagnostics)
                {
                    if (diagnostic.Severity == DiagnosticSeverity.Warning)
                        diagnostics.WriteLine("W " + diagnostic);
                    else if (diagnostic.Severity == DiagnosticSeverity.Error)
                        diagnostics.WriteLine(diagnostic);
                }
                return result.Success;
            }
        }

        private static bool IsScript(TypeDefinition type)
        {
            if (!type.IsClass || type.IsAbstract || type.IsValueType || type.HasGenericParameters ||
                !type.Methods.Any(method => method.IsConstructor && !method.IsStatic && !method.HasParameters))
                return false;

            var parent = type.BaseType;
            for (int depth = 0; parent != null && depth <= type.Module.Types.Count; ++depth)
            {
                if (parent.Scope.Name == "Pitaya.ScriptCore" && parent.FullName == "Pitaya.Behaviour")
                    return true;

                if (parent.Scope != type.Module)
                    return false;

                parent = type.Module.GetType(parent.GetElementType().FullName)?.BaseType;
            }
            return false;
        }
    }
}

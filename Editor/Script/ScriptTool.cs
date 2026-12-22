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
                    bool build = args[0] == "build";
                    string assembly = build ? Path.Combine(output, "GameLogic.dll") : args[1];
                    var program = CreateProgram(output, build);
                    if (build && !Compile(program, assembly, diagnostics))
                        return 1;

                    using (var module = ModuleDefinition.ReadModule(assembly))
                    using (var list = new StreamWriter(Path.Combine(output, "types.txt"), false, Utf8))
                    {
                        // Cecil determines eligibility. Roslyn supplies the declaring files, including partial classes.
                        foreach (var type in module.Types.Where(IsScript))
                        {
                            list.Write(type.FullName);
                            var symbol = program.GetTypeByMetadataName(type.FullName);
                            if (symbol != null)
                            {
                                foreach (var path in symbol.DeclaringSyntaxReferences.Select(s => s.SyntaxTree.FilePath).Distinct())
                                    list.Write("\t" + path);
                            }
                            list.WriteLine();
                        }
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

        private static IEnumerable<SyntaxTree> ReadSources(string output, bool build)
        {
            string list = Path.Combine(output, "sources.txt");
            if (!build && !File.Exists(list))
                yield break;

            var options = new CSharpParseOptions(LanguageVersion.CSharp7_3, preprocessorSymbols: new[] { "TRACE", "NETFRAMEWORK", "NET472" });
            foreach (var path in File.ReadLines(list))
            {
                string source;
                try
                {
                    source = File.ReadAllText(path);
                }
                catch (Exception error) when (!build && (error is IOException || error is UnauthorizedAccessException))
                {
                    // A missing source must not hide the other types in a prebuilt assembly.
                    continue;
                }
                yield return CSharpSyntaxTree.ParseText(source, options, path, Utf8);
            }
        }

        private static CSharpCompilation CreateProgram(string output, bool build)
        {
            var sources = ReadSources(output, build);
            if (!build)
                return CSharpCompilation.Create("GameLogic", sources);

            string engine = AppDomain.CurrentDomain.BaseDirectory;
            string framework = Path.Combine(engine, "mono", "lib", "mono", "4.7.2-api");
            var references = new List<MetadataReference>();
            foreach (string name in new[] { "mscorlib", "System", "System.Core", "System.Data", "System.Drawing",
                "System.Numerics", "System.Runtime.Serialization", "System.Xml", "System.Xml.Linq", "System.IO.Compression.FileSystem" })
            {
                references.Add(MetadataReference.CreateFromFile(Path.Combine(framework, name + ".dll")));
            }
            references.Add(MetadataReference.CreateFromFile(Path.Combine(engine, "Pitaya.ScriptCore.dll")));

            return CSharpCompilation.Create("GameLogic", sources, references,
                new CSharpCompilationOptions(OutputKind.DynamicallyLinkedLibrary, optimizationLevel: OptimizationLevel.Release));
        }

        private static bool Compile(CSharpCompilation program, string assembly, TextWriter diagnostics)
        {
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

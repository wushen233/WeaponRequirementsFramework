-- Project-local bootstrap copied from FO4/tools/lib. No fixed checkout depth.
function resolve_fo4_workspace_root(project_root)
    local explicit = os.getenv("FO4_WORKSPACE_ROOT")
    local root = explicit and explicit ~= "" and path.absolute(explicit) or path.absolute(project_root)
    if not explicit or explicit == "" then
        while not os.isfile(path.join(root, "game.workspace.json")) do
            local parent = path.directory(root)
            if not parent or parent == root then
                raise("game.workspace.json was not found above " .. project_root)
            end
            root = parent
        end
    end
    if not os.isfile(path.join(root, "game.workspace.json")) or
       not os.isfile(path.join(root, "vendor", "cpp", "commonlibf4", "commonlibf4.lock.json")) then
        raise("Expected a marked FO4 workspace with the locked CommonLibF4 profile: " .. root)
    end
    return path.normalize(root)
end

vim.keymap.set("n", "<F5>", function()
	vim.cmd("write")
	local build_output = vim.fn.system("make all")
	if vim.v.shell_error ~= 0 then
		vim.notify(build_output, vim.log.levels.ERROR)
		return
	end
	require("dap").run({
		type = "codelldb",
		request = "launch",
		name = "Debug ccwebserver",
		program = vim.fn.getcwd() .. "/build/debug/ccwebserver",
		args = { "-p 8080", "-l 5" },
		cwd = vim.fn.getcwd(),
	})
end, { desc = "Build and debug ccwebserver" })

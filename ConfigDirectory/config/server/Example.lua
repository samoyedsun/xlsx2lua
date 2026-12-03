-- ConstConfig   key:常量类型  type:事件类型  subType:事件子类型  value:条件参数  field1:子表字段1  field2:子表字段2 
local ConstConfig = {
	[1] = {
		[1] = {
			["numaaa"] = 4,
			["ertert"] = {{name = "文莱1", id=1332},{name = "文莱2", id=1333}},
			["oioweirower"] = 4,
		},
		[2] = {
			["lsdjlfsjdf"] = ConditonConfig[1],
			["lskdjflskf"] = 4.345345,
			["jjkljkl"] = -3.345345,
		},
	},
	[7] = {
		[3] = {
			["uiouiouio"] = 3,
			["nbmbnm"] = 3,
			["rtyrty"] = 3,
		},
	},
	[10] = {
		[1] = {
			["ertert"] = {
				field1 = 34,
				field2 = [[法宝进阶]],
			},
			["yuouio"] = 2,
			["oipio"] = 2,
		},
		[2] = {
			["oiooio"] = 2,
			["rndvh"] = 2,
		},
	},
}

-- ConditionConfig   id:条件类型  type:事件类型  param:条件参数  desc:条件描述  rewards:条件奖励 
local ConditionConfig = {
	[1] = {
		[1] = {
			{
				param = 4,
				desc = [[aa你好]],
				rewards = {{itemId=11,amount=2},{itemId=20,amount=2}},
			},
			{
				param = 8,
				desc = [[12啊哈哈]],
				rewards = {{itemId=11,amount=2},{itemId=20,amount=2}},
			},
		},
		[2] = {
			{
			},
			{
				param = 4.34535,
				desc = [[真是666]],
				rewards = {{itemId=11,amount=2},{itemId=20,amount=2}},
			},
			{
				param = -3.34535,
				desc = [[真是666]],
				rewards = {{itemId=11,amount=2},{itemId=20,amount=2}},
			},
		},
	},
	[7] = {
		[3] = {
			{
				param = 3,
				desc = [[真是666]],
				rewards = {{itemId=11,amount=2},{itemId=20,amount=2}},
			},
			{
				param = 3,
				desc = [[真是666]],
				rewards = {{itemId=11,amount=2},{itemId=20,amount=2}},
			},
			{
				param = 3,
				desc = [[真是666]],
				rewards = {{itemId=11,amount=2},{itemId=20,amount=2}},
			},
		},
	},
	[10] = {
		[1] = {
			{
				param = 3,
				desc = [[真是666]],
				rewards = {{itemId=11,amount=2},{itemId=20,amount=2}},
			},
			{
				param = 2,
				desc = [[真是666]],
				rewards = {{itemId=11,amount=2},{itemId=20,amount=2}},
			},
		},
		[2] = {
			{
				param = 2,
				desc = [[真是666]],
				rewards = {{itemId=11,amount=2},{itemId=20,amount=2}},
			},
			{
				param = 2,
				desc = [[真是666]],
				rewards = {{itemId=11,amount=2},{itemId=20,amount=2}},
			},
			{
				param = 2,
				desc = [[真是666]],
				rewards = {{itemId=11,amount=2},{itemId=20,amount=2}},
			},
		},
	},
}

-- TaskConfig   id:编号  type:任务类型  desc:任务描述  condition:任务条件  rewards:任务奖励 
local TaskConfig = {
	{
		id = 1,
		type = 4,
		desc = [[aa你"好]],
		condition = ConditionConfig[1],
		rewards = {{itemId=11,amount=2},{itemId=20,amount=2}},
	},
	{
		id = 1,
		type = 8,
		desc = [[12啊""哈哈]],
		condition = ConditionConfig[1],
		rewards = {{itemId=11,amount=2},{itemId=20,amount=2}},
	},
	{
		id = 1,
		type = 0,
		desc = [[]],
		rewards = {},
	},
	{
		id = 1,
		type = 4.34535,
		desc = [[真是6'66]],
		condition = ConditionConfig[1],
		rewards = {{itemId=11,amount=2},{itemId=20,amount=2}},
	},
	{
		id = 1,
		type = -3.34535,
		desc = [[真是''666]],
		condition = ConditionConfig[1],
		rewards = {{itemId=11,amount=2},{itemId=20,amount=2}},
	},
	{
		id = 7,
		type = 3,
		desc = [[真是666]],
		condition = ConditionConfig[1],
		rewards = {{itemId=11,amount=2},{itemId=20,amount=2}},
	},
	{
		id = 7,
		type = 3,
		desc = [[真是666]],
		condition = ConditionConfig[1],
		rewards = {{itemId=11,amount=2},{itemId=20,amount=2}},
	},
	{
		id = 7,
		type = 3,
		desc = [[真是666]],
		condition = ConditionConfig[1],
		rewards = {{itemId=11,amount=2},{itemId=20,amount=2}},
	},
	{
		id = 10,
		type = 3,
		desc = [[真是666]],
		condition = ConditionConfig[1],
		rewards = {{itemId=11,amount=2},{itemId=20,amount=2}},
	},
	{
		id = 10,
		type = 2,
		desc = [[真是666]],
		condition = ConditionConfig[1],
		rewards = {{itemId=11,amount=2},{itemId=20,amount=2}},
	},
	{
		id = 10,
		type = 2,
		desc = [[真是666]],
		condition = ConditionConfig[1],
		rewards = {{itemId=11,amount=2},{itemId=20,amount=2}},
	},
	{
		id = 10,
		type = 2,
		desc = [[真是666]],
		condition = ConditionConfig[1],
		rewards = {{itemId=11,amount=2},{itemId=20,amount=2}},
	},
	{
		id = 10,
		type = 2,
		desc = [[真是666]],
		condition = ConditionConfig[1],
		rewards = {{itemId=11,amount=2},{itemId=20,amount=2}},
	},
}

-- Root   key:键  value:值 
local Root = {
	["openLevel"] = 30,
	["openOpd"] = 8,
	["TaskConfig"] = TaskConfig,
	["ConditionConfig"] = ConditionConfig,
	["ConstConfig"] = ConstConfig,
}

return Root

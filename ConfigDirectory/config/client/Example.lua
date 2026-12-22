-- ArrayDemo   group:分组编号  name:名称  type:名称  value:数值 
local ArrayDemo = {
	[1] = {
		orange = {
			value = 456,
		},
		apple = {
			["a"] = {
				value = 10,
			},
			["b"] = {
				value = 20,
			},
		},
		banana = {
			["a"] = {
				value = 5,
			},
		},
	},
	[2] = {
		a = {
			value = 7,
		},
	},
	[3] = {
		aaa = {
			["a"] = {
				value = 100,
			},
		},
		apple = {
			["b"] = {
				value = 200,
			},
		},
	},
}

-- ConstConfig   key:常量类型  type:事件类型  subType:事件子类型  value1:单值  value2:单值  field1:子表字段1  field2:子表字段2 
local ConstConfig = {
	[1] = {
		[21] = {
			value1 = 4,
		},
		[23] = {
			["a"] = {
				value1 = 45,
			},
			["b"] = {
				value1 = 34,
			},
		},
		[24] = {
			["lsdjlfsjdf"] = {
				value1 = 3,
				value2 = 345345,
				field1 = 34,
			},
			["lskdjflskf"] = {
				value1 = 4.345345,
			},
		},
		[11] = {
			["asdkfhas"] = {
			},
			["ertert"] = {
				value1 = {{name = "文莱1", id=1332},{name = "文莱2", id=1333}},
			},
			["oioweirower"] = {
				value1 = 4,
			},
		},
		[2] = {
			["lsdjlfsjdf"] = {
				value1 = ConditonConfig[1],
			},
			["lskdjflskf"] = {
				value1 = 4.345345,
			},
			["jjkljkl"] = {
				value1 = -3.345345,
			},
		},
	},
	[7] = {
		[3] = {
			["uiouiouio"] = {
				value1 = 3,
				value2 = 345345,
				field1 = 34,
			},
			["nbmbnm"] = {
				value1 = 3,
				value2 = 567567,
			},
			["rtyrty"] = {
				field1 = 34,
				field2 = [[法宝进阶]],
			},
		},
	},
	[10] = {
		[1] = {
			["ertert"] = {
				value1 = "哈哈哈，绝了",
				field1 = 34,
				field2 = [[法宝进阶]],
			},
			["yuouio"] = {
				value2 = [[哈哈啊哈666]],
			},
		},
		[2] = {
			["oipio1"] = {
				value1 = 3,
				value2 = 345345,
				field1 = 34,
			},
			["oipio2"] = {
				value1 = 3,
				value2 = 567567,
			},
		},
		[3] = {
			["oipio1"] = {
				value1 = 23,
			},
			["oipio2"] = {
				value1 = 24,
			},
			["oipio3"] = {
				value1 = 56,
			},
			["oipio4"] = {
				value1 = 78,
			},
		},
	},
}

-- ConditionConfig   id:条件类型  type:事件类型  param:条件参数  desc:条件描述  rewards:条件奖励 
local ConditionConfig = {
	[1] = {
		[1] = {
			param = 4,
			desc = [[aa你好]],
			rewards = {{itemId=11,amount=2},{itemId=20,amount=2}},
		},
		[2] = {
			param = 8,
			desc = [[12啊哈哈]],
			rewards = {{itemId=11,amount=2},{itemId=20,amount=2}},
		},
		[3] = {
		},
		[4] = {
			param = 4.34535,
			desc = [[真是666]],
			rewards = {{itemId=11,amount=2},{itemId=20,amount=2}},
		},
		[5] = {
			param = -3.34535,
			desc = [[真是666]],
			rewards = {{itemId=11,amount=2},{itemId=20,amount=2}},
		},
	},
	[7] = {
		[1] = {
			param = 3,
			desc = [[真是666]],
			rewards = {{itemId=11,amount=2},{itemId=20,amount=2}},
		},
		[2] = {
			param = 3,
			desc = [[真是666]],
			rewards = {{itemId=11,amount=2},{itemId=20,amount=2}},
		},
	},
	[8] = {
		param = 3,
		desc = [[真是666]],
		rewards = {{itemId=11,amount=2},{itemId=20,amount=2}},
	},
	[10] = {
		[1] = {
			param = 3,
			desc = [[真是666]],
			rewards = {{itemId=11,amount=2},{itemId=20,amount=2}},
		},
		[2] = {
			param = 2,
			desc = [[真是666]],
			rewards = {{itemId=11,amount=2},{itemId=20,amount=2}},
		},
		[3] = {
			param = 2,
			desc = [[真是666]],
			rewards = {{itemId=11,amount=2},{itemId=20,amount=2}},
		},
		[4] = {
			param = 2,
			desc = [[真是666]],
			rewards = {{itemId=11,amount=2},{itemId=20,amount=2}},
		},
		[5] = {
			param = 2,
			desc = [[真是666]],
			rewards = {{itemId=11,amount=2},{itemId=20,amount=2}},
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

-- Root   key:键  value:值  kind:类别 
local Root = {
	openLevel = 30,
	openOpd = 8,
	TaskConfig = TaskConfig,
	ConditionConfig = {
		value = ConditionConfig,
		kind = 1,
	},
	ConstConfig = ConstConfig,
	ArrayDemo = ArrayDemo,
}

return Root


		if (typeof TWC.I2.jobs == "undefined" || !TWC.I2.jobs)
		{
			TWC.I2.jobs =
			[
				
				{
					"name":"Queue Status",
					"security":"2",
					"summary":"Report the status of the job queues in the Executioner process.",
					"category":"JobManagement",
					"param":[
						
					],
					"workRequest":[
						
							{
								"name":"getQueueStatus",
								"queue":"Admin"
							}
							
							 
					]
					}
					
					 ,
				{
					"name":"Get I2Process Status",
					"security":"2",
					"summary":"Shows the status of processes managed by the I2 Service. Leave File parameter empty.",
					"category":"",
					"param":[
						
							{
								"name":"CommandId",
								"type":"String",
								"_text":"IBOSS command ID."				
								
							}
							
							
					],
					"workRequest":[
						
							{
								"name":"getI2ProcessStatus",
								"queue":"Command"
							}
							
							 
					]
					}
					
					 ,
				{
					"name":"Get BIOS Info",
					"security":"2",
					"summary":"Returns information about BIOS installed on the Star. Leave File parameter empty.",
					"category":"",
					"param":[
						
							{
								"name":"CommandId",
								"type":"String",
								"_text":"IBOSS command ID."				
								
							}
							
							
					],
					"workRequest":[
						
							{
								"name":"getBiosInfo",
								"queue":"Command"
							}
							
							 
					]
					}
					
					 ,
				{
					"name":"Retrieve BackChannel NIC Properties",
					"security":"2",
					"summary":"Get BackChannel NIC TCP/IP Properties",
					"category":"",
					"param":[
						
							{
								"name":"CommandId",
								"type":"String",
								"_text":"IBOSS command ID."				
								
							}
							
							
					],
					"workRequest":[
						
							{
								"name":"getBackChannelNicProperties",
								"queue":"Command"
							}
							
							 
					]
					}
					
					 ,
				{
					"name":"Retrieve TS_In NIC Properties",
					"security":"2",
					"summary":"Get TS_In NIC TCP/IP Properties",
					"category":"I2JRConfiguration",
					"param":[
						
							{
								"name":"CommandId",
								"type":"String",
								"_text":"IBOSS command ID."				
								
							}
							
							
					],
					"workRequest":[
						
							{
								"name":"getTsInNicProperties",
								"queue":"Command"
							}
							
							 
					]
					}
					
					 ,
				{
					"name":"Retrieve TS_Out NIC Properties",
					"security":"2",
					"summary":"Get TS_Out NIC TCP/IP Properties",
					"category":"I2JRConfiguration",
					"param":[
						
							{
								"name":"CommandId",
								"type":"String",
								"_text":"IBOSS command ID."				
								
							}
							
							
					],
					"workRequest":[
						
							{
								"name":"getTsOutNicProperties",
								"queue":"Command"
							}
							
							 
					]
					}
					
					 ,
				{
					"name":"Set BackChannel NIC Properties",
					"security":"2",
					"summary":"Set BackChannel NIC TCP/IP Properties. If you leave IP address empty, it will be set to DHCP.",
					"category":"",
					"param":[
						
							{
								"name":"Dns2",
								"type":"String",
								"_text":"Backchannel DNS 2 (Alternate Dns)."				
								
							}
							
							,
							{
								"name":"Dns1",
								"type":"String",
								"_text":"Backchannel DNS 1 (Preferred Dns)."				
								
							}
							
							,
							{
								"name":"Gateway",
								"type":"String",
								"_text":"Backchannel Gateway."				
								
							}
							
							,
							{
								"name":"Netmask",
								"type":"String",
								"_text":"Backchannel Netmask."				
								
							}
							
							,
							{
								"name":"IpAddress",
								"type":"String",
								"_text":"Backchannel IP Address."				
								
							}
							
							,
							{
								"name":"CommandId",
								"type":"String",
								"_text":"IBOSS command ID."				
								
							}
							
							
					],
					"workRequest":[
						
							{
								"name":"setBackChannelNicProperties",
								"queue":"Command"
							}
							
							 
					]
					}
					
					 ,
				{
					"name":"Get Bundle Versions",
					"security":"2",
					"summary":"Returns info about Managed and ChangeSet StarBundle versions. Leave File parameter empty.",
					"category":"",
					"param":[
						
							{
								"name":"CommandId",
								"type":"String",
								"_text":"IBOSS command ID."				
								
							}
							
							
					],
					"workRequest":[
						
							{
								"name":"getBundleVersions",
								"queue":"Command"
							}
							
							 
					]
					}
					
					 
			]
			}
		
#pragma once
#include "Composite.h"

namespace gamelib
{
	// Note any derivative of Behavior
	// will cause Tick() to run:
	// 1) OnInitialize() function if (status is non-running)
	// 2) run update() function
	// 3) OnTerminate function if (status is non-running)

	// A selector composite runs each child behavior in order of priority until one succeeds
	// remembers its running child, not its successful child.
	class Selector : public Composite
	{
	protected:

		virtual ~Selector() override = default;

		virtual void OnInitialize() override
		{
			// Select the highest priority behavior,i.e. the first in the list
			child = children.begin();
		}


		Status Update(const unsigned long deltaMs) override
		{
			// Persistently keep running the last successful child
			while(child != children.end())
			{
				const auto childStatus = (*child)->Tick(deltaMs);

				// If any child succeeds or is running, we do too
				if(childStatus != Status::Failure)
				{					
					return childStatus;
				}

				++child;
			}

			return Status::Failure;
		}
		
		Behaviors::iterator child	{}; // the child selector keeps running its current child until it fails....
	};
}

// SPDX-License-Identifier: GPL-2.0+
/*
 * Copyright 2015 Broadcom Corporation.
 */

#include <config.h>
#include <asm/io.h>
#include <asm/arch/sysmap.h>
#include <asm/kona-common/clk.h>
#include <linux/delay.h>
#include <linux/bitops.h>
#include <log.h>

#include "dwc2_udc_otg_priv.h"
#include "bcm_udc_otg.h"

/* GOTGCTL is the first global register; bits per drivers/usb/common/dwc2_core.h */
#define GOTGCTL_OFFSET		0x000
#define GOTGCTL_BVALOVAL	BIT(7)
#define GOTGCTL_BVALOEN		BIT(6)
#define GOTGCTL_AVALOVAL	BIT(5)
#define GOTGCTL_AVALOEN		BIT(4)

void otg_phy_init(struct dwc2_udc *dev)
{
	/* turn on the USB OTG clocks */
	clk_usb_otg_enable((void *)HSOTG_BASE_ADDR);

	/* set Phy to driving mode */
	wfld_clear(HSOTG_CTRL_BASE_ADDR + HSOTG_CTRL_PHY_P1CTL_OFFSET,
		   HSOTG_CTRL_PHY_P1CTL_NON_DRIVING_MASK);

	udelay(100);

	/* clear Soft Disconnect */
	wfld_clear(HSOTG_BASE_ADDR + HSOTG_DCTL_OFFSET,
		   HSOTG_DCTL_SFTDISCON_MASK);

	/* invoke Reset (active low) */
	wfld_clear(HSOTG_CTRL_BASE_ADDR + HSOTG_CTRL_PHY_P1CTL_OFFSET,
		   HSOTG_CTRL_PHY_P1CTL_SOFT_RESET_MASK);

	/* Reset needs to be asserted for 2ms */
	udelay(2000);

	/* release Reset */
	wfld_set(HSOTG_CTRL_BASE_ADDR + HSOTG_CTRL_PHY_P1CTL_OFFSET,
		 HSOTG_CTRL_PHY_P1CTL_SOFT_RESET_MASK,
		 HSOTG_CTRL_PHY_P1CTL_SOFT_RESET_MASK);

	/*
	 * Force A/B session valid.
	 *
	 * On boards like baffinlite, VBUS is handled by the MUIC (FSA9485) rather
	 * than the USB transceiver, so the core cannot detect B-session valid and
	 * may wait indefinitely. The Linux port handles this by forcing
	 * GOTGCTL_BSESVLD for peripheral mode, but its existing path depends on
	 * driver-model probing and does not apply when dwc2_udc_probe() is called
	 * directly. Apply the override here instead.
	 *
	 * Enable the override bits before setting their values; value bits are
	 * ignored while their enable bits are clear.
	 */

	wfld_set(HSOTG_BASE_ADDR + GOTGCTL_OFFSET,
		 GOTGCTL_AVALOEN | GOTGCTL_BVALOEN,
		 GOTGCTL_AVALOEN | GOTGCTL_BVALOEN);
	wfld_set(HSOTG_BASE_ADDR + GOTGCTL_OFFSET,
		 GOTGCTL_AVALOVAL | GOTGCTL_BVALOVAL,
		 GOTGCTL_AVALOVAL | GOTGCTL_BVALOVAL);

	debug("%s: gotgctl=%08x\n", __func__,
	      readl(HSOTG_BASE_ADDR + GOTGCTL_OFFSET));
}

void otg_phy_off(struct dwc2_udc *dev)
{
	/* Soft Disconnect */
	wfld_set(HSOTG_BASE_ADDR + HSOTG_DCTL_OFFSET,
		 HSOTG_DCTL_SFTDISCON_MASK,
		 HSOTG_DCTL_SFTDISCON_MASK);

	/* set Phy to non-driving (reset) mode */
	wfld_set(HSOTG_CTRL_BASE_ADDR + HSOTG_CTRL_PHY_P1CTL_OFFSET,
		 HSOTG_CTRL_PHY_P1CTL_NON_DRIVING_MASK,
		 HSOTG_CTRL_PHY_P1CTL_NON_DRIVING_MASK);
}
